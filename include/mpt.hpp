#pragma once
#include <memory>
#include <vector>
#include <atomic>
#include <cstring>
#include "hash_provider.hpp"
#include "concurrency.hpp"
#include "persistence.hpp"

struct alignas(8) MPTNode
{
    enum Type
    {
        LEAF = 0,
        EXTENSION = 1,
        BRANCH = 2
    };
    Type type;
    std::vector<uint8_t> path;
    std::vector<uint8_t> value;
    std::vector<std::shared_ptr<MPTNode>> children;

    MPTNode(Type t) : type(t)
    {
        if (t == BRANCH)
            children.resize(16);
    }
};

class MerklePatriciaTrie
{
    mutable std::atomic<void *> root_{nullptr};
    SimpleHashProvider hasher_;

    std::vector<uint8_t> to_nibbles(const std::vector<uint8_t> &key) const
    {
        std::vector<uint8_t> n;
        n.reserve(key.size() * 2);
        for (uint8_t b : key)
        {
            n.push_back(b >> 4);
            n.push_back(b & 0x0F);
        }
        return n;
    }

    std::vector<uint8_t> hash_node(const MPTNode &n) const
    {
        std::vector<uint8_t> buf;
        buf.push_back(static_cast<uint8_t>(n.type));
        buf.insert(buf.end(), n.path.begin(), n.path.end());
        if (!n.value.empty())
        {
            uint16_t sz = static_cast<uint16_t>(n.value.size());
            buf.insert(buf.end(), reinterpret_cast<uint8_t *>(&sz), reinterpret_cast<uint8_t *>(&sz) + 2);
            buf.insert(buf.end(), n.value.begin(), n.value.end());
        }
        if (n.type == MPTNode::BRANCH)
        {
            for (const auto &child : n.children)
            {
                auto h = child ? hash_node(*child) : std::vector<uint8_t>(32, 0);
                buf.insert(buf.end(), h.begin(), h.end());
            }
        }
        return hasher_.hash(buf.data(), buf.size());
    }

    std::shared_ptr<MPTNode> insert(std::shared_ptr<MPTNode> node,
                                    const std::vector<uint8_t> &key_nibbles,
                                    const std::vector<uint8_t> &value,
                                    size_t depth) const
    {
        if (!node)
        {
            auto leaf = std::make_shared<MPTNode>(MPTNode::LEAF);
            leaf->path = std::vector<uint8_t>(key_nibbles.begin() + depth, key_nibbles.end());
            leaf->value = value;
            return leaf;
        }

        if (node->type == MPTNode::LEAF)
        {
            size_t common = 0;
            const auto &p = node->path;
            size_t max_common = std::min(p.size(), key_nibbles.size() - depth);
            while (common < max_common && p[common] == key_nibbles[depth + common])
                ++common;

            if (common == p.size() && depth + common == key_nibbles.size())
            {
                auto new_leaf = std::make_shared<MPTNode>(*node);
                new_leaf->value = value;
                return new_leaf;
            }

            auto branch = std::make_shared<MPTNode>(MPTNode::BRANCH);
            if (common == p.size())
            {
                branch->children[key_nibbles[depth + common]] =
                    insert(nullptr, key_nibbles, value, depth + common + 1);
                branch->value = node->value;
            }
            else
            {
                auto old_leaf = std::make_shared<MPTNode>(MPTNode::LEAF);
                old_leaf->path = std::vector<uint8_t>(p.begin() + common + 1, p.end());
                old_leaf->value = node->value;
                branch->children[p[common]] = old_leaf;

                if (depth + common == key_nibbles.size())
                {
                    branch->value = value;
                }
                else
                {
                    branch->children[key_nibbles[depth + common]] =
                        insert(nullptr, key_nibbles, value, depth + common + 1);
                }
            }

            if (common == 0)
                return branch;

            auto ext = std::make_shared<MPTNode>(MPTNode::EXTENSION);
            ext->path = std::vector<uint8_t>(p.begin(), p.begin() + common);
            ext->children.push_back(branch);
            return ext;
        }

        return node;
    }

    std::shared_ptr<MPTNode> load_root() const
    {
        EpochManager::enter();
        void *ptr = root_.load(std::memory_order_acquire);
        auto sp = ptr ? *static_cast<std::shared_ptr<MPTNode> *>(ptr) : nullptr;
        EpochManager::leave();
        return sp;
    }

public:
    std::vector<uint8_t> get(const std::vector<uint8_t> &key) const
    {
        auto root = load_root();
        if (!root)
            return {};
        auto nibbles = to_nibbles(key);
        auto node = root;
        size_t i = 0;
        while (node && i < nibbles.size())
        {
            if (node->type == MPTNode::LEAF)
            {
                auto expected = std::vector<uint8_t>(nibbles.begin() + i, nibbles.end());
                return (node->path == expected) ? node->value : std::vector<uint8_t>{};
            }
            else if (node->type == MPTNode::EXTENSION)
            {
                if (i + node->path.size() > nibbles.size())
                    return {};
                if (!std::equal(node->path.begin(), node->path.end(), nibbles.begin() + i))
                    return {};
                i += node->path.size();
                node = node->children.empty() ? nullptr : node->children[0];
            }
            else
            { 
                uint8_t idx = nibbles[i++];
                if (idx >= 16 || !node->children[idx])
                    return {};
                node = node->children[idx];
            }
        }
        if (node && node->type == MPTNode::BRANCH && !node->value.empty())
            return node->value;
        return {}; 
    }

    void put(const std::vector<uint8_t> &key, const std::vector<uint8_t> &value)
    {
        auto nibbles = to_nibbles(key);
        while (true)
        {
            void *old_ptr = root_.load(std::memory_order_relaxed);
            auto old_shared = old_ptr ? *static_cast<std::shared_ptr<MPTNode> *>(old_ptr) : nullptr;
            auto new_shared = insert(old_shared, nibbles, value, 0);

            auto *new_ptr = new std::shared_ptr<MPTNode>(std::move(new_shared));

            if (root_.compare_exchange_weak(old_ptr, new_ptr, std::memory_order_acq_rel))
            {
                if (old_ptr)
                {
                    EpochManager::defer([old_ptr]()
                                        { delete static_cast<std::shared_ptr<MPTNode> *>(old_ptr); });
                }
                EpochManager::advance_epoch();
                break;
            }
            delete new_ptr; 
        }
    }

    std::vector<uint8_t> root_hash() const
    {
        auto r = load_root();
        return r ? hash_node(*r) : std::vector<uint8_t>(32, 0);
    }

    std::shared_ptr<MerklePatriciaTrie> snapshot() const
    {
        auto snap = std::make_shared<MerklePatriciaTrie>();
        snap->root_ = root_.load(std::memory_order_acquire);
        return snap;
    }

    ~MerklePatriciaTrie()
    {
        void *p = root_.load();
        if (p)
            delete static_cast<std::shared_ptr<MPTNode> *>(p);
    }
};