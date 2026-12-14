template <typename Value>
struct StringEntry {
    const char* key;
    Value value;

    StringEntry(const char* k, Value v)
        : key(k),
          value(v) {}
};

// The tables are small, and reading the entries here instead of copying them during
// static initialization keeps the lookup independent of initialization order.
template <typename Value, size_t N>
class StringLookup {
public:
    explicit StringLookup(const StringEntry<Value> (&entries)[N])
        : entries_(entries) {}

    const Value* find(nonstd::string_view key) const {
        for (size_t i = 0; i < N; ++i)
            if (nonstd::string_view(entries_[i].key) == key) return &entries_[i].value;

        return 0;
    }

private:
    const StringEntry<Value>* entries_;
};

template <typename Value, size_t N>
inline StringLookup<Value, N> make_string_lookup(const StringEntry<Value> (&entries)[N]) {
    return StringLookup<Value, N>(entries);
}
