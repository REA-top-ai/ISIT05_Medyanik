module;

#include <fstream>
#include <stdexcept>
#include <iostream>
#include <limits>
#include <string>
#include <utility>

module list;
import idx_binary_file;

List::List(int value, List *owner) : value(value), head(owner), tail(nullptr) {
}

List::List(const char *filename) : List() {
    std::ifstream input(filename, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Cannot open list: " + std::string(filename));
    }
    int value;
    while (binary_file::read_int(input, value)) {
        add(value);
    }
}

List::~List() {
    if (head == this) {
        clear();
    }
}

List::List(const List &other) : List() {
    if (other.head != &other) {
        throw std::logic_error("Only a whole list can be copied");
    }

    for (const List *node = other.next; node != nullptr; node = node->next) {
        add(node->value);
    }
}

List &List::operator=(const List &other) {
    if (this != &other) {
        List copy(other);
        *this = std::move(copy);
    }
    return *this;
}

List::List(List &&other) noexcept(false) : List() {
    *this = std::move(other);
}

List &List::operator=(List &&other) noexcept(false) {
    if (this == &other) {
        return *this;
    }
    if (head != this || other.head != &other) {
        throw std::logic_error("Only whole lists can be moved");
    }

    clear();
    next = other.next;
    tail = other.empty() ? this : other.tail;
    size_ = other.size_;

    if (next != nullptr) {
        next->previous = this;
    }
    for (List *node = next; node != nullptr; node = node->next) {
        node->head = this;
    }

    other.next = nullptr;
    other.tail = &other;
    other.size_ = 0;
    return *this;
}

void List::insert_after(List *previous, int value) {
    if (size_ == std::numeric_limits<int>::max()) {
        throw std::length_error("List is too large");
    }
    List *node = new List(value, this);
    node->previous = previous;
    node->next = previous->next;
    if (node->next != nullptr) {
        node->next->previous = node;
    } else {
        tail = node;
    }
    previous->next = node;
    ++size_;
}

void List::add(int value) {
    insert_after(tail, value);
}

void List::remove(const List *node) {
    if (node == nullptr || node == this || node->head != this) {
        return;
    }

    node->previous->next = node->next;
    if (node->next != nullptr) {
        node->next->previous = node->previous;
    } else {
        tail = node->previous;
    }

    delete node;
    --size_;
}

void List::serialize(const char *filename) const {
    if (!check_invariant() || head != this) {
        throw std::logic_error("List invariant violated");
    }

    binary_file::save(filename, [this](std::ostream &output) {
        for (const List *node = next; node != nullptr; node = node->next) {
            binary_file::write_int(output, node->value);
        }
    });
}

void List::push_front(int value) {
    insert_after(this, value);
}

void List::push_back(int value) {
    add(value);
}

List *List::node_at(int index) const {
    List *node = next;
    for (int i = 0; i < index; ++i) {
        node = node->next;
    }
    return node;
}

bool List::insert(int index, int value) {
    if (index < 0 || index > size_) {
        return false;
    }
    if (index == 0) {
        push_front(value);
    } else if (index == size_) {
        add(value);
    } else {
        insert_after(node_at(index - 1), value);
    }
    return true;
}

bool List::remove_at(int index) {
    if (index < 0 || index >= size_) {
        return false;
    }
    remove(node_at(index));
    return true;
}

bool List::remove_value(int value) {
    for (List *node = next; node != nullptr; node = node->next) {
        if (node->value == value) {
            remove(node);
            return true;
        }
    }
    return false;
}

bool List::get(int index, int &value) const {
    if (index < 0 || index >= size_) {
        return false;
    }
    value = node_at(index)->value;
    return true;
}

int List::find(int value) const {
    int index = 0;
    for (const List *node = next; node != nullptr; node = node->next, ++index) {
        if (node->value == value) {
            return index;
        }
    }
    return -1;
}

int List::size() const {
    return size_;
}

bool List::empty() const {
    return size_ == 0;
}

bool List::check_invariant() const {
    const List *owner = head;
    if (owner == nullptr || owner->head != owner ||
        owner->previous != nullptr || owner->size_ < 0) {
        return false;
    }

    const List *previous = owner;
    const List *node = owner->next;
    int count = 0;
    bool found = this == owner;

    while (node != nullptr) {
        if (count == owner->size_ || node->head != owner ||
            node->previous != previous) {
            return false;
        }
        if (node == this) {
            found = true;
        }
        ++count;
        previous = node;
        node = node->next;
    }

    return found && count == owner->size_ && owner->tail == previous;
}

void List::clear() {
    while (next != nullptr) {
        remove(next);
    }
}

void List::print() const {
    std::cout << "[";
    for (const List *node = next; node != nullptr; node = node->next) {
        std::cout << node->value;
        if (node->next != nullptr) {
            std::cout << ", ";
        }
    }
    std::cout << "]\n";
}
