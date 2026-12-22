#ifndef BPLUSTREE_H
#define BPLUSTREE_H

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Utils.h"

// B+ tree from a unique key to a row number, ordered by Utils::compareValues.
//
// All entries live in the leaves, which are linked for range scans. Inner
// nodes only guide the search: children[i] holds keys below keys[i], and
// children[i + 1] holds keys from keys[i] upwards. Every node except the
// root stays at least half full, so the height is O(log n).
template <std::size_t MaxKeys = 64>
class BPlusTree
{
    static_assert(MaxKeys >= 3);

public:
    BPlusTree() : root(std::make_unique<Node>(true)) {}

    // Returns false, changing nothing, if the key is already present.
    bool insert(const std::string& key, std::size_t row)
    {
        bool added = false;
        std::optional<Split> split = insertInto(*root, key, row, added);

        if(split)
        {
            // The root split, so the tree grows one level at the top
            auto newRoot = std::make_unique<Node>(false);
            newRoot->keys.push_back(std::move(split->key));
            newRoot->children.push_back(std::move(root));
            newRoot->children.push_back(std::move(split->right));
            root = std::move(newRoot);
        }

        count += added;
        return added;
    }

    // Returns false if the key is not present.
    bool erase(const std::string& key)
    {
        if(!eraseFrom(*root, key))
            return false;

        if(!root->leaf && root->keys.empty())
        {
            // Move the child out first: assigning directly would destroy its owner
            std::unique_ptr<Node> child = std::move(root->children[0]);
            root = std::move(child);
        }

        count--;
        return true;
    }

    std::optional<std::size_t> find(const std::string& key) const
    {
        const Node& leaf = leafFor(key);
        std::size_t i = lowerBound(leaf, key);

        if(i == leaf.keys.size() || Utils::compareValues(leaf.keys[i], key) != 0)
            return std::nullopt;

        return leaf.rows[i];
    }

    // Calls visit(key, row) in key order, starting at the first key >= low
    // (or the smallest key if low is null), until visit returns false.
    template <class Visit>
    void scan(const std::string* low, Visit visit) const
    {
        const Node* leaf = low ? &leafFor(*low) : &firstLeaf();
        std::size_t i = low ? lowerBound(*leaf, *low) : 0;

        for(; leaf; leaf = leaf->next, i = 0)
        {
            for(; i < leaf->keys.size(); i++)
            {
                if(!visit(leaf->keys[i], leaf->rows[i]))
                    return;
            }
        }
    }

    std::size_t size() const { return count; }

    std::size_t height() const
    {
        std::size_t levels = 1;

        for(const Node* node = root.get(); !node->leaf; node = node->children[0].get())
            levels++;

        return levels;
    }

    // For tests: throws if any rule of the tree is broken.
    void validate() const
    {
        validateNode(*root, nullptr, nullptr, true);

        std::size_t seen = 0;
        const std::string* previous = nullptr;

        scan(nullptr, [&](const std::string& key, std::size_t)
        {
            require(!previous || Utils::compareValues(*previous, key) < 0, "leaves out of order");
            previous = &key;
            seen++;
            return true;
        });

        require(seen == count, "wrong size");
    }

private:
    static constexpr std::size_t MinKeys = MaxKeys / 2;

    struct Node
    {
        explicit Node(bool isLeaf) : leaf(isLeaf) {}

        bool leaf;
        std::vector<std::string> keys;
        std::vector<std::size_t> rows;                  // leaf only, one per key
        std::vector<std::unique_ptr<Node>> children;    // inner only, keys + 1
        Node* next = nullptr;                           // leaf only
    };

    // A full node hands its upper half to the parent as a new node.
    struct Split
    {
        std::string key;
        std::unique_ptr<Node> right;
    };

    std::unique_ptr<Node> root;
    std::size_t count = 0;

    static std::size_t lowerBound(const Node& node, const std::string& key)
    {
        auto it = std::lower_bound(node.keys.begin(), node.keys.end(), key,
            [](const std::string& a, const std::string& b) { return Utils::compareValues(a, b) < 0; });
        return static_cast<std::size_t>(it - node.keys.begin());
    }

    static std::size_t childFor(const Node& node, const std::string& key)
    {
        auto it = std::upper_bound(node.keys.begin(), node.keys.end(), key,
            [](const std::string& a, const std::string& b) { return Utils::compareValues(a, b) < 0; });
        return static_cast<std::size_t>(it - node.keys.begin());
    }

    const Node& leafFor(const std::string& key) const
    {
        const Node* node = root.get();

        while(!node->leaf)
            node = node->children[childFor(*node, key)].get();

        return *node;
    }

    const Node& firstLeaf() const
    {
        const Node* node = root.get();

        while(!node->leaf)
            node = node->children[0].get();

        return *node;
    }

    // Moves the elements from position start onwards into a new vector.
    template <class T>
    static std::vector<T> takeFrom(std::vector<T>& from, std::size_t start)
    {
        auto first = from.begin() + static_cast<std::ptrdiff_t>(start);
        std::vector<T> taken(std::make_move_iterator(first), std::make_move_iterator(from.end()));
        from.erase(first, from.end());
        return taken;
    }

    template <class T>
    static void insertAt(std::vector<T>& list, std::size_t i, T value)
    {
        list.insert(list.begin() + static_cast<std::ptrdiff_t>(i), std::move(value));
    }

    template <class T>
    static T removeAt(std::vector<T>& list, std::size_t i)
    {
        T value = std::move(list[i]);
        list.erase(list.begin() + static_cast<std::ptrdiff_t>(i));
        return value;
    }

    template <class T>
    static void appendAll(std::vector<T>& to, std::vector<T>& from)
    {
        to.insert(to.end(), std::make_move_iterator(from.begin()), std::make_move_iterator(from.end()));
    }

    std::optional<Split> insertInto(Node& node, const std::string& key, std::size_t row, bool& added)
    {
        if(node.leaf)
        {
            std::size_t i = lowerBound(node, key);

            if(i < node.keys.size() && Utils::compareValues(node.keys[i], key) == 0)
                return std::nullopt;

            insertAt(node.keys, i, key);
            insertAt(node.rows, i, row);
            added = true;
        }
        else
        {
            std::size_t i = childFor(node, key);
            std::optional<Split> split = insertInto(*node.children[i], key, row, added);

            if(split)
            {
                insertAt(node.keys, i, std::move(split->key));
                insertAt(node.children, i + 1, std::move(split->right));
            }
        }

        if(node.keys.size() <= MaxKeys)
            return std::nullopt;

        return splitNode(node);
    }

    static Split splitNode(Node& node)
    {
        std::size_t middle = node.keys.size() / 2;
        auto right = std::make_unique<Node>(node.leaf);

        if(node.leaf)
        {
            // The middle key is copied up, because leaves hold every key
            right->keys = takeFrom(node.keys, middle);
            right->rows = takeFrom(node.rows, middle);
            right->next = node.next;
            node.next = right.get();
            return {right->keys.front(), std::move(right)};
        }

        // In an inner node the middle key moves up
        right->keys = takeFrom(node.keys, middle + 1);
        right->children = takeFrom(node.children, middle + 1);
        std::string up = std::move(node.keys.back());
        node.keys.pop_back();
        return {std::move(up), std::move(right)};
    }

    bool eraseFrom(Node& node, const std::string& key)
    {
        if(node.leaf)
        {
            std::size_t i = lowerBound(node, key);

            if(i == node.keys.size() || Utils::compareValues(node.keys[i], key) != 0)
                return false;

            removeAt(node.keys, i);
            removeAt(node.rows, i);
            return true;
        }

        std::size_t i = childFor(node, key);

        if(!eraseFrom(*node.children[i], key))
            return false;

        if(node.children[i]->keys.size() < MinKeys)
            refill(node, i);

        return true;
    }

    // Child i is less than half full. Borrow one entry from a neighbour that
    // can spare it, otherwise merge with a neighbour.
    static void refill(Node& parent, std::size_t i)
    {
        if(i > 0 && parent.children[i - 1]->keys.size() > MinKeys)
            borrowFromLeft(parent, i);
        else if(i + 1 < parent.children.size() && parent.children[i + 1]->keys.size() > MinKeys)
            borrowFromRight(parent, i);
        else
            mergeWithNext(parent, i > 0 ? i - 1 : i);
    }

    static void borrowFromLeft(Node& parent, std::size_t i)
    {
        Node& left = *parent.children[i - 1];
        Node& child = *parent.children[i];
        std::string& separator = parent.keys[i - 1];

        if(child.leaf)
        {
            insertAt(child.keys, 0, removeAt(left.keys, left.keys.size() - 1));
            insertAt(child.rows, 0, removeAt(left.rows, left.rows.size() - 1));
            separator = child.keys.front();
        }
        else
        {
            // Rotate: separator comes down, the neighbour's key goes up
            insertAt(child.keys, 0, std::move(separator));
            separator = removeAt(left.keys, left.keys.size() - 1);
            insertAt(child.children, 0, removeAt(left.children, left.children.size() - 1));
        }
    }

    static void borrowFromRight(Node& parent, std::size_t i)
    {
        Node& child = *parent.children[i];
        Node& right = *parent.children[i + 1];
        std::string& separator = parent.keys[i];

        if(child.leaf)
        {
            child.keys.push_back(removeAt(right.keys, 0));
            child.rows.push_back(removeAt(right.rows, 0));
            separator = right.keys.front();
        }
        else
        {
            child.keys.push_back(std::move(separator));
            separator = removeAt(right.keys, 0);
            child.children.push_back(removeAt(right.children, 0));
        }
    }

    static void mergeWithNext(Node& parent, std::size_t i)
    {
        Node& left = *parent.children[i];
        std::unique_ptr<Node> right = removeAt(parent.children, i + 1);
        std::string separator = removeAt(parent.keys, i);

        if(left.leaf)
            left.next = right->next;
        else
            left.keys.push_back(std::move(separator));

        appendAll(left.keys, right->keys);
        appendAll(left.rows, right->rows);
        appendAll(left.children, right->children);
    }

    static void require(bool condition, const char* message)
    {
        if(!condition)
            throw std::logic_error(std::string("B+ tree: ") + message);
    }

    // Returns the height below this node. Keys must be in [low, high).
    static std::size_t validateNode(const Node& node, const std::string* low, const std::string* high, bool isRoot)
    {
        require(node.keys.size() <= MaxKeys, "node too full");
        require(isRoot || node.keys.size() >= MinKeys, "node too empty");

        for(std::size_t i = 0; i < node.keys.size(); i++)
        {
            require(!i || Utils::compareValues(node.keys[i - 1], node.keys[i]) < 0, "keys out of order");
            require(!low || Utils::compareValues(*low, node.keys[i]) <= 0, "key below range");
            require(!high || Utils::compareValues(node.keys[i], *high) < 0, "key above range");
        }

        if(node.leaf)
        {
            require(node.rows.size() == node.keys.size(), "row count");
            return 1;
        }

        require(node.children.size() == node.keys.size() + 1, "child count");
        std::size_t height = 0;

        for(std::size_t i = 0; i < node.children.size(); i++)
        {
            std::size_t h = validateNode(*node.children[i], i ? &node.keys[i - 1] : low,
                                         i < node.keys.size() ? &node.keys[i] : high, false);
            require(!i || h == height, "leaves at different depths");
            height = h;
        }

        return height + 1;
    }
};

#endif
