module;

#include <fstream>
#include <stdexcept>
#include <iostream>
#include <limits>
#include <string>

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

void List::remove(List *node) {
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
