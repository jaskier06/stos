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
}

#endif // CXX_STACK_H
