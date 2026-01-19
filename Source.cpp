#include <iostream>
#include <vector>
#include <string>
#include <cctype>
#include <limits>
#include <fstream>
#include <ctime>
#include <cstdlib>

using namespace std;

// Класс хеш-таблицы с методом открытой адресации и квадратичным пробированием
class HashTable {
private:
    // Структура для хранения элементов таблицы
    struct Entry {
        string key;      // Ключ в формате "БцццББ"
        int value;       // Значение (целое число)
        bool isOccupied; // Флаг занятости ячейки
        bool isDeleted;  // Флаг удаления (tombstone)

        // Конструктор по умолчанию
        Entry() : key(""), value(0), isOccupied(false), isDeleted(false) {}
    };

    vector<Entry> table; // Вектор для хранения элементов таблицы
    int size;            // Текущий размер таблицы
    int count;           // Количество элементов в таблице (без учета удаленных)

    // Константы для ограничений таблицы
    const int MAX_SIZE = 3000;                // Максимальный размер таблицы
    const double LOAD_FACTOR_THRESHOLD = 0.7; // Порог коэффициента заполнения для рехэширования

    // Хеш-функция для ключа формата "БцццББ"
    int hashFunction(const string& key) const {
        int hash = 0;
        hash += (toupper(key[0]) - 'A' + 1) * 100000; // Первая буква (сотни тысяч)
        hash += (key[1] - '0') * 1000;                // Первая цифра (тысячи)
        hash += (key[2] - '0') * 100;                 // Вторая цифра (сотни)
        hash += (key[3] - '0') * 10;                  // Третья цифра (десятки)
        hash += (toupper(key[4]) - 'A' + 1);          // Четвертая буква (единицы)
        hash += (toupper(key[5]) - 'A' + 1) * 100;    // Пятая буква (сотни)
        return hash % size;                           // Приведение к размеру таблицы
    }

    // Функция квадратичного пробирования
    int quadraticProbing(int hash, int attempt) const {
        return (hash + attempt * attempt) % size;
    }

    // Внутренняя функция вставки элемента
    bool insertInternal(const string& key, int value, bool checkRehash = true) {
        int h = hashFunction(key);        // Вычисление хеш-значения
        int attempt = 0;                  // Номер попытки (итерации пробирования)
        int firstDeletedIndex = -1;       // Индекс первой удаленной ячейки (tombstone)

        // Поиск места для вставки
        while (attempt < size) {
            int idx = quadraticProbing(h, attempt); // Вычисление индекса с учетом пробирования

            // Нашли пустую ячейку
            if (!table[idx].isOccupied) {
                int target = idx;  // по умолчанию используем текущий индекс
                if (firstDeletedIndex != -1) {
                    target = firstDeletedIndex;  // если есть удаленная ячейка, используем ее
                };
                table[target].key = key;
                table[target].value = value;
                table[target].isOccupied = true;
                table[target].isDeleted = false;
                count++; // Увеличиваем счетчик элементов

                // Проверка необходимости рехэширования
                if (checkRehash) {
                    double lf = (double)count / size;
                    if (lf > LOAD_FACTOR_THRESHOLD && size < MAX_SIZE) {
                        rehash();
                    }
                }
                return true; // Успешная вставка
            }

            // Нашли удаленную ячейку (запоминаем первую)
            if (table[idx].isOccupied && table[idx].isDeleted && firstDeletedIndex == -1) {
                firstDeletedIndex = idx;
            }

            // Нашли существующий ключ (дубликат)
            if (table[idx].isOccupied && !table[idx].isDeleted && table[idx].key == key) {
                return false;  // Ключ уже существует
            }
            attempt++; // Переход к следующей попытке
        }

        // Если нашли удаленную ячейку, вставляем туда
        if (firstDeletedIndex != -1) {
            table[firstDeletedIndex].key = key;
            table[firstDeletedIndex].value = value;
            table[firstDeletedIndex].isOccupied = true;
            table[firstDeletedIndex].isDeleted = false;
            count++;
            return true;
        }

        // Если таблица заполнена, пытаемся рехэшировать
        if (size < MAX_SIZE) {
            rehash();
            return insertInternal(key, value, false);
        }
        return false; // Не удалось вставить
    }

    // Рехэширование таблицы (увеличение размера)
    void rehash() {
        cout << "\n--- Рехэширование: расширение таблицы ---\n";
        int newSize = min(size * 2, MAX_SIZE); // Удваиваем размер (но не более MAX_SIZE)
        vector<Entry> oldTable = table;        // Сохраняем старую таблицу

        // Создаем новую таблицу увеличенного размера
        table.clear();
        table.resize(newSize);
        size = newSize;
        count = 0; // Сброс счетчика элементов

        // Перехеширование всех элементов из старой таблицы
        for (const auto& entry : oldTable) {
            if (entry.isOccupied && !entry.isDeleted) {
                insertInternal(entry.key, entry.value, false);
            }
        }
        cout << "Новый размер: " << size << "\n";
    }

    // Генерация случайного ключа в формате "БцццББ"
    string generateRandomKey() const {
        string key;
        key += char('A' + (rand() % 26)); // Первая буква A-Z
        key += char('0' + (rand() % 10)); // Первая цифра 0-9
        key += char('0' + (rand() % 10)); // Вторая цифра 0-9
        key += char('0' + (rand() % 10)); // Третья цифра 0-9
        key += char('A' + (rand() % 26)); // Четвертая буква A-Z
        key += char('A' + (rand() % 26)); // Пятая буква A-Z
        return key;
    }

public:
    // Конструктор с начальным размером таблицы
    HashTable(int initialSize = 10) {
        size = initialSize;
        table.resize(size);
        count = 0;
        srand(static_cast<unsigned>(time(nullptr))); // Инициализация генератора случайных чисел
    }

    // Валидация ключа: проверка формата "БцццББ" (латиница верхний регистр)
    bool isValidKey(const string& key) const {
        if (key.length() != 6) return false; // Проверка длины

        // Проверка первой буквы (A-Z)
        if (key[0] < 'A' || key[0] > 'Z') return false;

        // Проверка цифр (позиции 1-3)
        for (int i = 1; i <= 3; i++) {
            if (key[i] < '0' || key[i] > '9') return false;
        }

        // Проверка последних двух букв (позиции 4-5)
        for (int i = 4; i <= 5; i++) {
            if (key[i] < 'A' || key[i] > 'Z') return false;
        }

        return true; // Ключ соответствует формату
    }

    // Автозаполнение таблицы случайными элементами
    void autoFillRandom(int numElements) {
        if (numElements <= 0) {
            cout << "Число для автозаполнения должно быть положительным\n";
            return;
        }
        for (int i = 0; i < numElements; i++) {
            string key = generateRandomKey(); // Генерация случайного ключа
            int value = 1 + rand() % 1000;    // Генерация случайного значения 1-1000
            insertInternal(key, value);       // Вставка элемента
        }
        cout << "Автозаполнение завершено. Добавлено примерно " << numElements << " элементов.\n";
    }

    // Публичный метод для вставки элемента (с проверкой формата ключа перед вызовом)
    bool insert(const string& key, int value) {
        bool ok = insertInternal(key, value);
        if (!ok) {
            cout << "Не удалось вставить — возможно, ключ уже существует или таблица полна\n";
        }
        return ok;
    }

    // Удаление элемента по ключу
    bool remove(const string& key) {
        int h = hashFunction(key);
        int attempt = 0;

        while (attempt < size) {
            int idx = quadraticProbing(h, attempt);

            // Нашли пустую ячейку - элемента нет
            if (!table[idx].isOccupied) {
                return false;
            }

            // Нашли нужный ключ (не удаленный)
            if (table[idx].isOccupied && !table[idx].isDeleted && table[idx].key == key) {
                table[idx].isDeleted = true; // Помечаем как удаленный (tombstone)
                count--; // Уменьшаем счетчик элементов
                return true; // Успешное удаление
            }
            attempt++;
        }
        return false; // Элемент не найден
    }

    // Поиск элемента по ключу
    bool searchByKey(const string& key, int& outValue) const {
        int h = hashFunction(key);
        int attempt = 0;

        while (attempt < size) {
            int idx = quadraticProbing(h, attempt);

            // Нашли пустую ячейку - элемента нет
            if (!table[idx].isOccupied) {
                return false;
            }

            // Нашли нужный ключ (не удаленный)
            if (table[idx].isOccupied && !table[idx].isDeleted && table[idx].key == key) {
                outValue = table[idx].value;
                return true; // Успешный поиск
            }
            attempt++;
        }
        return false; // Элемент не найден
    }

    // Поиск элемента по номеру сегмента (индексу в таблице)
    void searchBySegment(int segment) const {
        if (segment < 0 || segment >= size) {
            cout << "Ошибка: неверный номер сегмента (должен быть 0 … " << size - 1 << ")\n";
            return;
        }

        const Entry& e = table[segment];
        if (e.isOccupied && !e.isDeleted) {
            // Ячейка занята и содержит элемент
            cout << "Сегмент " << segment << ": ключ = " << e.key << ", значение = " << e.value << "\n";
        }
        else if (e.isOccupied && e.isDeleted) {
            // Ячейка содержит удаленный элемент (tombstone)
            cout << "Сегмент " << segment << ": был удалён (tombstone)\n";
        }
        else {
            // Ячейка пуста
            cout << "Сегмент " << segment << ": пуст\n";
        }
    }

    // Отображение содержимого таблицы
    void display() const {
        cout << "\n--- Содержимое хеш-таблицы (size = " << size << ", count = " << count << ") ---\n";
        bool any = false; // Флаг наличия элементов

        for (int i = 0; i < size; i++) {
            if (table[i].isOccupied && !table[i].isDeleted) {
                cout << i << ": " << table[i].key << " -> " << table[i].value << "\n";
                any = true;
            }
        }

        if (!any) {
            cout << "(таблица пуста)\n";
        }
    }

    // Экспорт данных в CSV файл для построения гистограммы распределения
    bool exportToFile(const string& filename) const {
        ofstream out(filename);
        if (!out.is_open()) {
            cout << "Ошибка: не удалось открыть файл " << filename << "\n";
            return false;
        }

        out << "Segment,Occupied\n"; // Заголовок CSV файла
        for (int i = 0; i < size; i++) {
            int occ = (table[i].isOccupied && !table[i].isDeleted) ? 1 : 0;
            out << i << "," << occ << "\n";
        }
        out.close();
        return true;
    }

    // Получение текущего размера таблицы
    int getSize() const { return size; }
};

// Функция для безопасного ввода целого числа с клавиатуры
int getIntFromUser(const string& prompt) {
    int x;
    while (true) {
        cout << prompt;
        if (cin >> x && x >= 0) { // Проверка на положительное число
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Очистка буфера ввода
            return x;
        }
        else {
            cout << "Ошибка ввода — введите целое число.\n";
            cin.clear(); // Сброс флагов ошибок
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Очистка буфера
        }
    }
}

// Основная функция программы
int main() {
    setlocale(LC_ALL, "ru"); // Установка русской локали для консоли
    HashTable ht; // Создание объекта хеш-таблицы

    // Основной цикл меню
    while (true) {
        cout << "\n==== МЕНЮ ====\n";
        cout << "1. Добавить элемент\n";
        cout << "2. Удалить элемент\n";
        cout << "3. Найти по ключу\n";
        cout << "4. Найти по сегменту\n";
        cout << "5. Просмотреть таблицу\n";
        cout << "6. Экспорт в файл (для гистограммы)\n";
        cout << "7. Автозаполнение случайными элементами\n";
        cout << "0. Выход\n";

        int choice = getIntFromUser("Выберите опцию: ");

        switch (choice) {
        case 1: { // Добавление элемента
            string key;
            // Цикл ввода ключа с проверкой формата
            do {
                cout << "Введите ключ (формат БцццББ): ";
                getline(cin, key);
                if (!ht.isValidKey(key)) {
                    cout << "Ошибка: формат ключа неверный. Пример правильного: A123BC\n";
                }
            } while (!ht.isValidKey(key));

            int value = getIntFromUser("Введите значение (целое): ");
            ht.insert(key, value);
        } break;

        case 2: { // Удаление элемента
            string key;
            do {
                cout << "Введите ключ для удаления (БцццББ): ";
                getline(cin, key);
                if (!ht.isValidKey(key)) {
                    cout << "Ошибка: формат ключа неверный. Попробуйте снова.\n";
                }
            } while (!ht.isValidKey(key));

            if (ht.remove(key)) {
                cout << "Элемент удалён (если ключ существовал).\n";
            }
            else {
                cout << "Элемент с таким ключом не найден.\n";
            }
        } break;

        case 3: { // Поиск по ключу
            string key;
            do {
                cout << "Введите ключ для поиска (БцццББ): ";
                getline(cin, key);
                if (!ht.isValidKey(key)) {
                    cout << "Ошибка: формат ключа неверный. Попробуйте снова.\n";
                }
            } while (!ht.isValidKey(key));

            int val;
            if (ht.searchByKey(key, val)) {
                cout << "Найдено: " << key << " -> " << val << "\n";
            }
            else {
                cout << "Элемент не найден.\n";
            }
        } break;

        case 4: { // Поиск по сегменту
            int seg = getIntFromUser("Введите номер сегмента (0 — " + to_string(ht.getSize() - 1) + "): ");
            ht.searchBySegment(seg);
        } break;

        case 5: // Просмотр всей таблицы
            ht.display();
            break;

        case 6: { // Экспорт в файл
            string fname;
            cout << "Введите имя файла (например, data.csv): ";
            getline(cin, fname);
            if (ht.exportToFile(fname)) {
                cout << "Экспорт завершён: " << fname << "\n";
            }
            else {
                cout << "Ошибка при экспорте.\n";
            }
        } break;

        case 7: { // Автозаполнение случайными элементами
            int n = getIntFromUser("Сколько случайных элементов добавить? ");
            ht.autoFillRandom(n);
        } break;

        case 0: // Выход из программы
            cout << "Выход из программы.\n";
            return 0;

        default: // Неверный выбор
            cout << "Неверный выбор, попробуйте снова.\n";
            break;
        }
    }

    return 0;
}