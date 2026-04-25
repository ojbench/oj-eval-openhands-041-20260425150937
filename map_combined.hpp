#ifndef SJTU_UTILITY_HPP
#define SJTU_UTILITY_HPP

#include <utility>

namespace sjtu {

template<class T1, class T2>
class pair {
public:
    T1 first;
    T2 second;

    constexpr pair() = default;
    constexpr pair(const pair &other) = default;
    constexpr pair(pair &&other) = default;

    template<class U1 = T1, class U2 = T2>
    constexpr pair(U1 &&x, U2 &&y)
        : first(std::forward<U1>(x)), second(std::forward<U2>(y)) {}

    template<class U1, class U2>
    constexpr pair(const pair<U1, U2> &other)
        : first(other.first), second(other.second) {}

    template<class U1, class U2>
    constexpr pair(pair<U1, U2> &&other)
        : first(std::move(other.first))
        ,second(std::move(other.second)) {}
};

template<class T1, class T2>
pair(T1, T2) -> pair<T1, T2>;

}

#endif

#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

#include <functional>
#include <cstddef>
#include <stdexcept>

namespace sjtu {

template<class Key, class T, class Compare = std::less<Key>>
class map {
public:
    typedef pair<const Key, T> value_type;

private:
    enum Color { RED, BLACK };
    
    struct Node {
        value_type *data;
        Node *left, *right, *parent;
        Color color;
        
        Node(const value_type &val, Node *p = nullptr)
            : data(new value_type(val)), left(nullptr), right(nullptr), parent(p), color(RED) {}
        
        Node(value_type &&val, Node *p = nullptr)
            : data(new value_type(std::move(val))), left(nullptr), right(nullptr), parent(p), color(RED) {}
        
        ~Node() {
            delete data;
        }
    };
    
    Node *root;
    Node *nil_node;
    size_t node_count;
    Compare comp;
    
    void init_nil() {
        nil_node = (Node*)::operator new(sizeof(Node));
        nil_node->data = nullptr;
        nil_node->color = BLACK;
        nil_node->left = nil_node->right = nil_node->parent = nullptr;
    }
    
    Node* minimum(Node* x) const {
        while (x != nil_node && x->left != nil_node) x = x->left;
        return x;
    }
    
    Node* maximum(Node* x) const {
        while (x != nil_node && x->right != nil_node) x = x->right;
        return x;
    }
    
    Node* successor(Node* x) const {
        if (x->right != nil_node) return minimum(x->right);
        Node* y = x->parent;
        while (y != nullptr && x == y->right) {
            x = y;
            y = y->parent;
        }
        return y ? y : nil_node;
    }
    
    Node* predecessor(Node* x) const {
        if (x->left != nil_node) return maximum(x->left);
        Node* y = x->parent;
        while (y != nullptr && x == y->left) {
            x = y;
            y = y->parent;
        }
        return y;
    }
    
    void left_rotate(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        if (y->left != nil_node) y->left->parent = x;
        y->parent = x->parent;
        if (x->parent == nullptr) root = y;
        else if (x == x->parent->left) x->parent->left = y;
        else x->parent->right = y;
        y->left = x;
        x->parent = y;
    }
    
    void right_rotate(Node* x) {
        Node* y = x->left;
        x->left = y->right;
        if (y->right != nil_node) y->right->parent = x;
        y->parent = x->parent;
        if (x->parent == nullptr) root = y;
        else if (x == x->parent->right) x->parent->right = y;
        else x->parent->left = y;
        y->right = x;
        x->parent = y;
    }
    
    void insert_fixup(Node* z) {
        while (z->parent && z->parent->color == RED) {
            if (z->parent == z->parent->parent->left) {
                Node* y = z->parent->parent->right;
                if (y->color == RED) {
                    z->parent->color = BLACK;
                    y->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->right) {
                        z = z->parent;
                        left_rotate(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    right_rotate(z->parent->parent);
                }
            } else {
                Node* y = z->parent->parent->left;
                if (y->color == RED) {
                    z->parent->color = BLACK;
                    y->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->left) {
                        z = z->parent;
                        right_rotate(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    left_rotate(z->parent->parent);
                }
            }
        }
        root->color = BLACK;
    }
    
    void transplant(Node* u, Node* v) {
        if (u->parent == nullptr) root = v;
        else if (u == u->parent->left) u->parent->left = v;
        else u->parent->right = v;
        v->parent = u->parent;  // Always update parent, even for nil_node
    }
    
    void erase_fixup(Node* x) {
        while (x != root && x->color == BLACK) {
            if (x == x->parent->left) {
                Node* w = x->parent->right;
                if (w->color == RED) {
                    w->color = BLACK;
                    x->parent->color = RED;
                    left_rotate(x->parent);
                    w = x->parent->right;
                }
                if (w->left->color == BLACK && w->right->color == BLACK) {
                    w->color = RED;
                    x = x->parent;
                } else {
                    if (w->right->color == BLACK) {
                        w->left->color = BLACK;
                        w->color = RED;
                        right_rotate(w);
                        w = x->parent->right;
                    }
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->right->color = BLACK;
                    left_rotate(x->parent);
                    x = root;
                }
            } else {
                Node* w = x->parent->left;
                if (w->color == RED) {
                    w->color = BLACK;
                    x->parent->color = RED;
                    right_rotate(x->parent);
                    w = x->parent->left;
                }
                if (w->right->color == BLACK && w->left->color == BLACK) {
                    w->color = RED;
                    x = x->parent;
                } else {
                    if (w->left->color == BLACK) {
                        w->right->color = BLACK;
                        w->color = RED;
                        left_rotate(w);
                        w = x->parent->left;
                    }
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->left->color = BLACK;
                    right_rotate(x->parent);
                    x = root;
                }
            }
        }
        x->color = BLACK;
    }
    
    void clear_tree(Node* node) {
        if (node == nil_node) return;
        clear_tree(node->left);
        clear_tree(node->right);
        delete node;
    }
    
    Node* copy_tree(Node* node, Node* parent, Node* other_nil) {
        if (node == other_nil) return nil_node;
        Node* new_node = new Node(*node->data, parent);
        new_node->color = node->color;
        new_node->left = copy_tree(node->left, new_node, other_nil);
        new_node->right = copy_tree(node->right, new_node, other_nil);
        return new_node;
    }

public:
    class const_iterator;
    class iterator {
        friend class map;
        friend class const_iterator;
    private:
        const map *m;
        Node *node;
        
        iterator(const map *m_, Node *n) : m(m_), node(n) {}
        
    public:
        iterator() : m(nullptr), node(nullptr) {}
        
        iterator operator++(int) {
            iterator tmp = *this;
            node = m->successor(node);
            return tmp;
        }
        
        iterator& operator++() {
            node = m->successor(node);
            return *this;
        }
        
        iterator operator--(int) {
            iterator tmp = *this;
            if (node == m->nil_node) node = m->maximum(m->root);
            else node = m->predecessor(node);
            return tmp;
        }
        
        iterator& operator--() {
            if (node == m->nil_node) node = m->maximum(m->root);
            else node = m->predecessor(node);
            return *this;
        }
        
        value_type& operator*() const { return *(node->data); }
        value_type* operator->() const { return node->data; }
        
        bool operator==(const iterator &rhs) const { return node == rhs.node; }
        bool operator==(const const_iterator &rhs) const { return node == rhs.node; }
        bool operator!=(const iterator &rhs) const { return node != rhs.node; }
        bool operator!=(const const_iterator &rhs) const { return node != rhs.node; }
    };
    
    class const_iterator {
        friend class map;
        friend class iterator;
    private:
        const map *m;
        Node *node;
        
        const_iterator(const map *m_, Node *n) : m(m_), node(n) {}
        
    public:
        const_iterator() : m(nullptr), node(nullptr) {}
        const_iterator(const iterator &other) : m(other.m), node(other.node) {}
        
        const_iterator operator++(int) {
            const_iterator tmp = *this;
            node = m->successor(node);
            return tmp;
        }
        
        const_iterator& operator++() {
            node = m->successor(node);
            return *this;
        }
        
        const_iterator operator--(int) {
            const_iterator tmp = *this;
            if (node == m->nil_node) node = m->maximum(m->root);
            else node = m->predecessor(node);
            return tmp;
        }
        
        const_iterator& operator--() {
            if (node == m->nil_node) node = m->maximum(m->root);
            else node = m->predecessor(node);
            return *this;
        }
        
        const value_type& operator*() const { return *(node->data); }
        const value_type* operator->() const { return node->data; }
        
        bool operator==(const iterator &rhs) const { return node == rhs.node; }
        bool operator==(const const_iterator &rhs) const { return node == rhs.node; }
        bool operator!=(const iterator &rhs) const { return node != rhs.node; }
        bool operator!=(const const_iterator &rhs) const { return node != rhs.node; }
    };
    
    map() : root(nullptr), node_count(0) {
        init_nil();
        root = nil_node;
    }
    
    map(const map &other) : node_count(other.node_count), comp(other.comp) {
        init_nil();
        root = copy_tree(other.root, nullptr, other.nil_node);
    }
    
    map& operator=(const map &other) {
        if (this != &other) {
            clear();
            comp = other.comp;
            root = copy_tree(other.root, nullptr, other.nil_node);
            node_count = other.node_count;
        }
        return *this;
    }
    
    ~map() {
        clear();
        ::operator delete(nil_node);
    }
    
    T& at(const Key &key) {
        Node* node = root;
        while (node != nil_node) {
            if (comp(key, node->data->first)) node = node->left;
            else if (comp(node->data->first, key)) node = node->right;
            else return node->data->second;
        }
        throw std::out_of_range("map::at");
    }
    
    const T& at(const Key &key) const {
        Node* node = root;
        while (node != nil_node) {
            if (comp(key, node->data->first)) node = node->left;
            else if (comp(node->data->first, key)) node = node->right;
            else return node->data->second;
        }
        throw std::out_of_range("map::at");
    }
    
    T& operator[](const Key &key) {
        Node* node = root;
        Node* parent = nullptr;
        while (node != nil_node) {
            parent = node;
            if (comp(key, node->data->first)) node = node->left;
            else if (comp(node->data->first, key)) node = node->right;
            else return node->data->second;
        }
        
        Node* z = new Node(value_type(key, T()), parent);
        z->left = z->right = nil_node;
        node_count++;
        
        if (parent == nullptr) root = z;
        else if (comp(key, parent->data->first)) parent->left = z;
        else parent->right = z;
        
        insert_fixup(z);
        return z->data->second;
    }
    
    const T& operator[](const Key &key) const {
        return at(key);
    }
    
    iterator begin() {
        return iterator(this, root == nil_node ? nil_node : minimum(root));
    }
    
    const_iterator cbegin() const {
        return const_iterator(this, root == nil_node ? nil_node : minimum(root));
    }
    
    iterator end() {
        return iterator(this, nil_node);
    }
    
    const_iterator cend() const {
        return const_iterator(this, nil_node);
    }
    
    bool empty() const { return node_count == 0; }
    size_t size() const { return node_count; }
    
    void clear() {
        clear_tree(root);
        root = nil_node;
        node_count = 0;
    }
    
    pair<iterator, bool> insert(const value_type &value) {
        Node* node = root;
        Node* parent = nullptr;
        
        while (node != nil_node) {
            parent = node;
            if (comp(value.first, node->data->first)) node = node->left;
            else if (comp(node->data->first, value.first)) node = node->right;
            else return pair<iterator, bool>(iterator(this, node), false);
        }
        
        Node* z = new Node(value, parent);
        z->left = z->right = nil_node;
        node_count++;
        
        if (parent == nullptr) root = z;
        else if (comp(value.first, parent->data->first)) parent->left = z;
        else parent->right = z;
        
        insert_fixup(z);
        return pair<iterator, bool>(iterator(this, z), true);
    }
    
    void erase(iterator pos) {
        Node* z = pos.node;
        Node* y = z;
        Node* x;
        Color y_original_color = y->color;
        
        if (z->left == nil_node) {
            x = z->right;
            transplant(z, z->right);
        } else if (z->right == nil_node) {
            x = z->left;
            transplant(z, z->left);
        } else {
            y = minimum(z->right);
            y_original_color = y->color;
            x = y->right;
            if (y->parent == z) {
                x->parent = y;  // Always set parent, even for nil_node
            } else {
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }
            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
            y->color = z->color;
        }
        
        delete z;
        node_count--;
        
        if (y_original_color == BLACK)
            erase_fixup(x);
    }
    
    size_t count(const Key &key) const {
        return find(key) != cend() ? 1 : 0;
    }
    
    iterator find(const Key &key) {
        Node* node = root;
        while (node != nil_node) {
            if (comp(key, node->data->first)) node = node->left;
            else if (comp(node->data->first, key)) node = node->right;
            else return iterator(this, node);
        }
        return end();
    }
    
    const_iterator find(const Key &key) const {
        Node* node = root;
        while (node != nil_node) {
            if (comp(key, node->data->first)) node = node->left;
            else if (comp(node->data->first, key)) node = node->right;
            else return const_iterator(this, node);
        }
        return cend();
    }
};

}

#endif
