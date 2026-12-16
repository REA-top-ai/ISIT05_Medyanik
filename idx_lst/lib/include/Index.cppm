module;

#include <vector>

export module index;
import list;

export struct SearchResult {
    int exact = 0;
    bool has_exact = false;
    int lower = 0;
    bool has_lower = false;
    int higher = 0;
    bool has_higher = false;
};

export class Index {
public:
    Index *left = nullptr;
    Index *right = nullptr;

    explicit Index(List *list);

    Index(const char *filename, List *list);

    ~Index();

    Index(const Index &) = delete;

    Index &operator=(const Index &) = delete;

    void add(List *node);

    SearchResult *search(int target) const;

    void rebalance();

    void serialize(const char *filename) const;

    void extractToList(List *list) const;

private:
    int value_ = 0;
    bool has_value_ = false;

    Index() = default;

    void build_balanced(const int *first, const int *last);

    std::vector<int> sorted_values() const;
};
