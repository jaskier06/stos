#ifndef CXX_STACK_H
#define CXX_STACK_H

#include <cstddef>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <memory>
#include <stdexcept>
#include <utility>

namespace cxx {

template <typename K, typename V, typename C = std::less<K>>
class stack {
  private:
    struct StackNode {
        K const* key_ptr;
        V value;

        StackNode(K const* k, V const& v) : key_ptr(k), value(v) {}
    };

    using MainList    = std::list<StackNode>;
    using HistoryList = std::list<typename MainList::iterator>;
    using KeyMap      = std::map<K, HistoryList, C>;

    struct Data {
        MainList main_list;
        KeyMap key_map;

        Data() = default;
        Data(Data const&) = delete;
        Data& operator=(Data const&) = delete;
    };

    std::shared_ptr<Data> data_;
    bool shareable_ = true;

    // --- Pomocnicze (Osoba A) ---
    // Zwraca gleboka kopie Data w O(n log n) bez dotykania this->data_
    static std::shared_ptr<Data> clone(Data const& src);

    // Wstawia (k, v) do konkretnego obiektu Data z silna gwarancja
    static void push_into(Data& target, K const& key, V const& value);

    // Usuwa z konkretnego obiektu Data z silna gwaranacja
    static void pop_from(Data& target, K const& key);

    // --- Pomocnicze (Osoba B) ---
    // Zwraca true, gdy stos nie ma zadnych elementow (!data_ lub pusta lista)
    bool is_empty() const noexcept;

  public:
    class const_iterator {
      private:
        using MapIter = typename KeyMap::const_iterator;

        MapIter it_{};
        bool valid_ = false;

        explicit const_iterator(MapIter it) noexcept : it_(it), valid_(true) {}

        friend class stack;

      public:
        using iterator_category = std::forward_iterator_tag;
        using value_type        = K;
        using difference_type   = std::ptrdiff_t;
        using pointer           = K const*;
        using reference         = K const&;

        const_iterator() noexcept = default;
        const_iterator(const_iterator const&) noexcept = default;
        const_iterator(const_iterator&&) noexcept = default;
        const_iterator& operator=(const_iterator const&) noexcept = default;
        const_iterator& operator=(const_iterator&&) noexcept = default;

        // TODO (Osoba B): implementacja ponizszych operatorow
        reference operator*() const noexcept;
        pointer operator->() const noexcept;
        const_iterator& operator++() noexcept;
        const_iterator operator++(int) noexcept;
        bool operator==(const_iterator const& other) const noexcept;
        bool operator!=(const_iterator const& other) const noexcept;
    };

    // --- Zarzadzanie cyklem zycia i zapis (Osoba A) ---
    stack() noexcept = default;
    stack(stack const& other);
    stack(stack&& other) noexcept;
    ~stack() noexcept = default;
    stack& operator=(stack other) noexcept;

    void push(K const& key, V const& value);
    std::size_t size() const noexcept;
    std::size_t count(K const& key) const;
    void clear() noexcept;

    // --- Usuwanie, dostep do elementow i iteratory (Osoba B) ---
    void pop();
    void pop(K const& key);

    std::pair<K const&, V&> front();
    std::pair<K const&, V const&> front() const;
    V& front(K const& key);
    V const& front(K const& key) const;

    const_iterator cbegin() const noexcept;
    const_iterator cend() const noexcept;
};

template <typename K, typename V, typename C>
std::size_t stack<K, V, C>::size() const noexcept {
    return data_ ? data_->main_list.size() : 0;
}

template <typename K, typename V, typename C>
std::size_t stack<K, V, C>::count(K const& key) const {
    if (!data_) return 0;
    auto it = data_->key_map.find(key);
    if (it != data_->key_map.end()) {
        return it->second.size();
    }
    return 0;
}

template <typename K, typename V, typename C>
void stack<K, V, C>::clear() noexcept {
    data_.reset();
    shareable_ = true;
}

template <typename K, typename V, typename C>
stack<K, V, C>::stack(stack&& other) noexcept :
    data_(std::move(other.data_)),
    shareable_(std::exchange(other.shareable_, true)) {}

template <typename K, typename V, typename C>
stack<K, V, C>& stack<K, V, C>::operator=(stack other) noexcept {
    std::swap(data_, other.data_);
    std::swap(shareable_, other.shareable_);
    return *this;
}

template <typename K, typename V, typename C>
void stack<K, V, C>::push_into(Data& target, K const& key, V const& value) {
    auto [it, inserted] = target.key_map.try_emplace(key);
    try {
        MainList temporary_node;
        temporary_node.emplace_back(std::addressof(it->first), value);

        HistoryList temporary_hist;
        temporary_hist.push_back(temporary_node.begin());

        target.main_list.splice(target.main_list.end(), temporary_node);
        it->second.splice(it->second.end(), temporary_hist);
    } catch (...) {
        if (inserted) {
            target.key_map.erase(it);
        }
        throw;
    }
}

template <typename K, typename V, typename C>
std::shared_ptr<typename stack<K, V, C>::Data>
stack<K, V, C>::clone(Data const& src) {
    auto new_data = std::make_shared<Data>();

    for (auto const& node : src.main_list) {
        push_into(*new_data, *node.key_ptr, node.value);
    }

    return new_data;
}

template <typename K, typename V, typename C>
stack<K, V, C>::stack(stack const& other) {
    if (!other.data_) {
        data_.reset();
        shareable_ = true;
    }
    else if (other.shareable_) {
        data_ = other.data_;
    }
    else {
        data_ = clone(*other.data_);
        shareable_ = true;
    }
}

template <typename K, typename V, typename C>
void stack<K, V, C>::push(K const& key, V const& value) {
    if (!data_) {
        auto new_data = std::make_shared<Data>();
        push_into(*new_data, key, value);
        data_ = std::move(new_data);
    }
    else if (data_.use_count() > 1) {
        auto new_data = clone(*data_);
        push_into(*new_data, key, value);
        data_ = std::move(new_data);
    }
    else {
        push_into(*data_, key, value);
    }
    shareable_ = true;
}

template <typename K, typename V, typename C>
bool stack<K, V, C>::is_empty() const noexcept {
    return !data_ || data_->main_list.empty();
}

template <typename K, typename V, typename C>
typename stack<K, V, C>::const_iterator::reference 
stack<K, V, C>::const_iterator::operator*() const noexcept {
    return it_->first;
}

template <typename K, typename V, typename C>
typename stack<K, V, C>::const_iterator::pointer
stack<K, V, C>::const_iterator::operator->() const noexcept {
    return std::addressof(it_->first);
}

template <typename K, typename V, typename C>
typename stack<K, V, C>::const_iterator&
stack<K, V, C>::const_iterator::operator++() noexcept {
    ++it_;
    return *this;
}

template <typename K, typename V, typename C>
typename stack<K, V, C>::const_iterator
stack<K, V, C>::const_iterator::operator++(int) noexcept {
    const_iterator prev_it = *this;
    it_++;
    return prev_it;
}

template <typename K, typename V, typename C>
bool stack<K, V, C>::const_iterator::operator==(
    const_iterator const& other) const noexcept {
    
    if (valid_ != other.valid_) {
        return false;
    }
    return !valid_ || it_ == other.it_;
}

template <typename K, typename V, typename C>
bool stack<K, V, C>::const_iterator::operator!=(
    const_iterator const& other) const noexcept {
    
    return !(*this == other);
}

template <typename K, typename V, typename C>
void stack<K, V, C>::pop_from(Data& target, K const& key) {
    auto it = target.key_map.find(key);
    if (it == target.key_map.end()) {
        throw std::invalid_argument("no element with this key");
    }
    auto node_it = it->second.back();
    it->second.pop_back();
    if (it->second.empty()) {
        target.key_map.erase(it);
    }
    target.main_list.erase(node_it); 
}

template <typename K, typename V, typename C>
void stack<K, V, C>::pop() {
    if (is_empty()) {
        throw std::invalid_argument("Pop on empty stack");
    }
    StackNode const& last_node = data_->main_list.back();
    if (data_.use_count() > 1) {
        auto new_data = clone(*data_);
        pop_from(*new_data, *last_node.key_ptr);
        data_ = std::move(new_data);
    }
    else {
        pop_from(*data_, *last_node.key_ptr);
    }
    shareable_ = true;
}

template <typename K, typename V, typename C>
void stack<K, V, C>::pop(K const& key) {
    if (!data_) {
        throw std::invalid_argument("Empty data");
    }
    else if (data_.use_count() > 1) {
        auto new_data = clone(*data_);
        pop_from(*new_data, key);
        data_ = std::move(new_data);
    }
    else {
        pop_from(*data_, key);
    }
    shareable_ = true;
}

template <typename K, typename V, typename C>
std::pair<K const&, V&> stack<K, V, C>::front() {
    if (is_empty()) {
        throw std::invalid_argument("Empty data");
    }
    if (data_.use_count() > 1) {
        auto new_data = clone(*data_);
        data_ = std::move(new_data);
    }
    shareable_ = false;
    StackNode& last_node = data_->main_list.back();
    return {*last_node.key_ptr, last_node.value};
}

template <typename K, typename V, typename C>
std::pair<K const&, V const&> stack<K, V, C>::front() const {
    if (is_empty()) {
        throw std::invalid_argument("Empty data");
    }
    StackNode const& last_node = data_->main_list.back();
    return {*last_node.key_ptr, last_node.value};
}

template <typename K, typename V, typename C>
V& stack<K, V, C>::front(K const& key) {
    if (is_empty()) {
        throw std::invalid_argument("Empty data");
    }
    auto it = data_->key_map.find(key);
    if (it == data_->key_map.end()) {
        throw std::invalid_argument("no element with this key");
    }
    if (data_.use_count() > 1) {
        auto new_data = clone(*data_);
        data_ = std::move(new_data);
        it = data_->key_map.find(key);
    }
    shareable_ = false;
    StackNode& last_node = *it->second.back();
    return last_node.value;
}

template <typename K, typename V, typename C>
V const& stack<K, V, C>::front(K const& key) const {
    if (is_empty()) {
        throw std::invalid_argument("Empty data");
    }
    auto it = data_->key_map.find(key);
    if (it == data_->key_map.end()) {
        throw std::invalid_argument("no element with this key");
    }
    StackNode const& last_node = *it->second.back();
    return last_node.value;
}

template <typename K, typename V, typename C>
typename stack<K, V, C>::const_iterator 
stack<K, V, C>::cbegin() const noexcept {
    if (is_empty()) {
        return const_iterator();
    }
    return const_iterator(data_->key_map.cbegin());
}

template <typename K, typename V, typename C>
typename stack<K, V, C>::const_iterator 
stack<K, V, C>::cend() const noexcept {
    if (is_empty()) {
        return const_iterator();
    }
    return const_iterator(data_->key_map.cend());
}

}

#endif
