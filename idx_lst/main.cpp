#include <iostream>
#include <memory>
#include <utility>

import list;
import index;

int main() {
    List list;

    // добавление в конец и в начало
    list.push_back(10);
    list.push_back(20);
    list.push_back(30);
    list.push_front(5);
    std::cout << "После добавления: ";
    list.print(); // [5, 10, 20, 30]

    // вставка по индексу
    list.insert(2, 15);
    std::cout << "После insert(2, 15): ";
    list.print(); // [5, 10, 15, 20, 30]

    // поиск и получение значения
    std::cout << "Индекс числа 20: " << list.find(20) << '\n';
    int value = 0;
    if (list.get(3, value)) {
        std::cout << "Элемент с индексом 3: " << value << '\n';
    }

    // удаление
    list.remove_at(0);
    list.remove_value(30);
    std::cout << "После удаления: ";
    list.print(); // [10, 15, 20]

    // проверка ошибок: индекс вне списка
    if (!list.remove_at(100)) {
        std::cout << "remove_at(100): такого индекса нет\n";
    }

    std::cout << "Размер: " << list.size() << '\n';

    list.clear();
    std::cout << "После clear, список пуст: " << (list.empty() ? "да" : "нет") << '\n';

    std::cout << "\nПравило пяти: List\n";
    list.add(10);
    list.add(20);

    List copy(list);
    copy.add(30);
    std::cout << "Оригинал: ";
    list.print();
    std::cout << "Независимая копия: ";
    copy.print();

    List assigned;
    assigned.add(99); // Проверка присваивания в непустой список
    assigned = copy;
    std::cout << "После копирующего присваивания: ";
    assigned.print();

    List moved(std::move(copy));
    std::cout << "После перемещения: ";
    moved.print();
    std::cout << "Исходная копия: ";
    copy.print();

    list = std::move(assigned);
    std::cout << "После перемещающего присваивания: ";
    list.print();
    std::cout << "Исходный список: ";
    assigned.print();

    std::cout << "\nПравило пяти: Index\n";
    Index tree(&list);
    tree.rebalance();
    Index tree_copy(tree);
    Index tree_assigned(&list);
    tree_assigned = tree_copy;
    Index tree_moved(std::move(tree_copy));
    tree = std::move(tree_assigned);

    const std::unique_ptr<SearchResult> result(tree_moved.search(20));
    std::cout << "Поиск в перемещённом дереве: " << result->exact << '\n';

    return 0;
}
