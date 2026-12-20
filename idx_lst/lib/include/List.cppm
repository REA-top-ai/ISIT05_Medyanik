export module list;

export class List {
public:
    int value = 0;
    List *head = this;
    List *tail = this;
    List *next = nullptr;
    List *previous = nullptr;

    List() = default;

    explicit List(const char *filename);

    ~List();

    List(const List &other);

    List &operator=(const List &other);

    List(List &&other);

    List &operator=(List &&other);

    void add(int value);

    void remove(List *node);

    void serialize(const char *filename) const;

    void push_front(int value);

    void push_back(int value);

    bool insert(int index, int value);

    bool remove_at(int index);

    bool remove_value(int value);

    bool get(int index, int &value) const;

    int find(int value) const;

    int size() const;

    bool empty() const;

    [[nodiscard]] bool check_invariant() const;

    void clear();

    void print() const;

private:
    int size_ = 0;

    List(int value, List *owner);

    void insert_after(List *previous, int value);

    List *node_at(int index) const;
};
