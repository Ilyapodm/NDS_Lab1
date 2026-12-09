#include "console_ui.hpp"
#include "tree/tree_streams.hpp"
#include "ui_actions.hpp"

#include <array>
#include <exception>
#include <iostream>
#include <string>

namespace {

TraversalOrder read_order() {
    const std::array orders{
        TraversalOrder::KLP, TraversalOrder::KPL, TraversalOrder::LPK,
        TraversalOrder::LKP, TraversalOrder::PLK, TraversalOrder::PKL
    };
    const int choice = ui::read_choice(
        "1 КЛП  2 КПЛ  3 ЛПК  4 ЛКП  5 ПЛК  6 ПКЛ: ", 1, 6);
    return orders[static_cast<std::size_t>(choice - 1)];
}

}  // namespace

void run_tree_ui(IntTree& tree) {
    while (true) {
        std::cout << "\nAVLTree<int, int>, записей: " << tree.size() << '\n';
        std::cout << "map и where работают со значениями; map сохраняет ключи.\n";
        ui::print_common_menu();
        std::cout << "20 DFS  21 BFS  22 reduce (строка в выбранном DFS-порядке)\n"
                  << "23 Извлечь поддерево по ключу корня\n"
                  << "24 Изменить значение по ключу  25 Диапазон ключей [от, до]\n";
        const int action = ui::read_value<int>("Действие: ");
        if (action == 0) {
            return;
        }
        try {
            if (ui::handle_common_action(action, tree)) {
                continue;
            }
            switch (action) {
            case 20:
                tree.for_each(read_order(), [](const int& key, const int& value) {
                    std::cout << key << ':' << value << ' ';
                });
                std::cout << '\n';
                break;
            case 21:
                std::cout << "BFS: ";
                tree.for_each_bfs([](const int& key, const int& value) {
                    std::cout << key << ':' << value << ' ';
                });
                std::cout << '\n';
                break;
            case 22: {
                const auto order = read_order();
                const auto joined = tree.reduce(std::string{},
                    [](std::string text, const int& key, const int& value) {
                        return text + std::to_string(key) + ":" + std::to_string(value) + " ";
                    }, order);
                std::cout << "Свёртка: " << joined << '\n';
                break;
            }
            case 23: {
                const int key = ui::read_value<int>("Ключ корня поддерева: ");
                // get_subtree creates an independent copy and preserves the original tree
                const auto subtree = tree.get_subtree(key);
                std::cout << "Поддерево: " << subtree
                          << "\nРазмер поддерева: " << subtree.size()
                          << "\nСериализация поддерева: " << subtree.serialize() << '\n';
                break;
            }
            case 24: {
                const int key = ui::read_value<int>("Ключ: ");
                const int value = ui::read_value<int>("Новое значение: ");
                const bool changed = tree.with_value(key, [&](int& stored) { stored = value; });
                std::cout << (changed ? "Значение изменено\n" : "Ключ отсутствует\n");
                break;
            }
            case 25: {
                const int lower = ui::read_value<int>("От ключа (включительно): ");
                const int upper = ui::read_value<int>("До ключа (включительно): ");
                std::cout << "Диапазон: ";
                tree.for_each_range(lower, upper, [](const int& key, const int& value) {
                    std::cout << key << ':' << value << ' ';
                });
                std::cout << '\n';
                break;
            }
            default:
                std::cout << "Неизвестное действие\n";
            }
        } catch (const std::exception& error) {
            std::cout << "Ошибка: " << error.what() << '\n';
        }
    }
}
