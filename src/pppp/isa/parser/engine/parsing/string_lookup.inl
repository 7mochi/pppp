inline unsigned string_hash(nonstd::string_view key) {
    unsigned hash = 2166136261u;
    for (size_t i = 0; i < key.size(); ++i) {
        hash ^= static_cast<unsigned char>(key[i]);
        hash *= 16777619u;
    }
    return hash;
}

template <typename Value>
struct StringEntry {
    nonstd::string_view key;
    Value value;
    unsigned hash;

    StringEntry()
        : value(),
          hash(0) {}
    StringEntry(nonstd::string_view k, Value v)
        : key(k),
          value(v),
          hash(string_hash(k)) {}
};

// static open-addressed table, built once
template <typename Value, size_t N>
class StringLookup {
public:
    static const size_t kCapacity = 2 * N;

    StringLookup(const StringEntry<Value> (&entries)[N])
        : max_key_size_(0) {
        for (size_t i = 0; i < kCapacity; ++i) slots_[i] = 0;
        for (size_t i = 0; i < N; ++i) {
            entries_[i] = entries[i];
            if (entries[i].key.size() > max_key_size_) max_key_size_ = entries[i].key.size();
            size_t slot = entries[i].hash % kCapacity;
            while (slots_[slot]) slot = (slot + 1) % kCapacity;
            slots_[slot] = i + 1;
        }
    }

    const Value* find(nonstd::string_view key) const {
        if (key.size() > max_key_size_) return 0;
        const unsigned hash = string_hash(key);
        size_t slot = hash % kCapacity;
        while (slots_[slot]) {
            const StringEntry<Value>& entry = entries_[slots_[slot] - 1];
            if (entry.hash == hash && entry.key == key) return &entry.value;
            slot = (slot + 1) % kCapacity;
        }
        return 0;
    }

private:
    StringEntry<Value> entries_[N];
    size_t slots_[kCapacity];
    size_t max_key_size_;
};

template <typename Value, size_t N>
inline StringLookup<Value, N> make_string_lookup(const StringEntry<Value> (&entries)[N]) {
    return StringLookup<Value, N>(entries);
}
