#include <iostream>
#include <vector>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <random>
#include <iomanip>
#include <string>
#include <sstream>
#include <locale>
#include <clocale>


using namespace std;
using namespace std::chrono;

// Структура для подсчета операций (сравнения и перестановки)
struct OperationStats {
    unsigned long long comparisons = 0;
    unsigned long long swaps = 0;
};

// ============================================================================
// 1. СОРТИРОВКА ВЫБОРОМ (SELECTION SORT)
// ============================================================================
void selection_sort(int* a, int n) {
    for (int i = 0; i < n - 1; ++i) {
        int min_idx = i;
        for (int j = i + 1; j < n; ++j) {
            if (a[j] < a[min_idx]) {
                min_idx = j;
            }
        }
        if (min_idx != i) {
            std::swap(a[i], a[min_idx]);
        }
    }
}

void selection_sort_counted(int* a, int n, OperationStats& stats) {
    for (int i = 0; i < n - 1; ++i) {
        int min_idx = i;
        for (int j = i + 1; j < n; ++j) {
            stats.comparisons++;
            if (a[j] < a[min_idx]) {
                min_idx = j;
            }
        }
        if (min_idx != i) {
            std::swap(a[i], a[min_idx]);
            stats.swaps++;
        }
    }
}

// ============================================================================
// 2. ПИРАМИДАЛЬНАЯ СОРТИРОВКА (HEAP SORT)
// ============================================================================
void heapify(int* a, int n, int i) {
    int largest = i;
    int left = 2 * i + 1;
    int right = 2 * i + 2;

    if (left < n && a[left] > a[largest])
        largest = left;

    if (right < n && a[right] > a[largest])
        largest = right;

    if (largest != i) {
        std::swap(a[i], a[largest]);
        heapify(a, n, largest);
    }
}

void heap_sort(int* a, int n) {
    for (int i = n / 2 - 1; i >= 0; --i)
        heapify(a, n, i);

    for (int i = n - 1; i > 0; --i) {
        std::swap(a[0], a[i]);
        heapify(a, i, 0);
    }
}

void heapify_counted(int* a, int n, int i, OperationStats& stats) {
    int largest = i;
    int left = 2 * i + 1;
    int right = 2 * i + 2;

    if (left < n) {
        stats.comparisons++;
        if (a[left] > a[largest])
            largest = left;
    }

    if (right < n) {
        stats.comparisons++;
        if (a[right] > a[largest])
            largest = right;
    }

    if (largest != i) {
        std::swap(a[i], a[largest]);
        stats.swaps++;
        heapify_counted(a, n, largest, stats);
    }
}

void heap_sort_counted(int* a, int n, OperationStats& stats) {
    for (int i = n / 2 - 1; i >= 0; --i)
        heapify_counted(a, n, i, stats);

    for (int i = n - 1; i > 0; --i) {
        std::swap(a[0], a[i]);
        stats.swaps++;
        heapify_counted(a, i, 0, stats);
    }
}

// ============================================================================
// 3. ВСТРОЕННАЯ СОРТИРОВКА STL
// ============================================================================
void stl_heap_sort(int* a, int n) {
    std::make_heap(a, a + n);
    std::sort_heap(a, a + n);
}

// ============================================================================
// ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
// ============================================================================
void generate_random(vector<int>& v, mt19937& rng) {
    uniform_int_distribution<int> dist(-1000000, 1000000);
    for (auto& x : v) x = dist(rng);
}

void generate_sorted(vector<int>& v) {
    for (size_t i = 0; i < v.size(); ++i) v[i] = static_cast<int>(i);
}

void generate_reversed(vector<int>& v) {
    int n = static_cast<int>(v.size());
    for (int i = 0; i < n; ++i) v[i] = n - i;
}

// Форматирование чисел с запятой, чтобы Excel не превращал числа в даты ("янв", "май")
string to_excel_num(double val, int precision = 3) {
    stringstream ss;
    ss << fixed << setprecision(precision) << val;
    string s = ss.str();
    for (char& c : s) {
        if (c == '.') c = ','; // точка заменяется на запятую для русской версии Excel
    }
    return s;
}

int main() {
    setlocale(LC_ALL, ""); 


    // Размеры из Таблицы 1 ТЗ
    const vector<int> SIZES = { 10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000 };

    string out_path = "D:/C++/results_selection_vs_heap.csv";
    ofstream csv(out_path);
    if (!csv.is_open()) {
        // Если файл открыт в Excel, Excel блокирует запись. Пишем во второй файл:
        out_path = "D:/C++/results_selection_vs_heap_clean.csv";
        csv.open(out_path);
        if (!csv.is_open()) {
            cerr << "Error: close Excel and run again!" << endl;
            return 1;
        }
    }

    // Запись UTF-8 BOM (Byte Order Mark), чтобы Excel на русском открывал текст без кракозябр
    csv << "\xEF\xBB\xBF";

    // Заголовки CSV (разделитель точка с запятой)
    csv << "Тип данных;Размер (N);Число тестов;Selection Sort (мкс);Heap Sort (мкс);STL Heap (мкс);"
        << "Сравнения Selection;Обмены Selection;Сравнения Heap;Обмены Heap\n";

    mt19937 rng(42);

    const vector<pair<string, string>> DATA_TYPES = {
        {"Случайный", "random"},
        {"Отсортированный", "sorted"},
        {"Обратный", "reversed"}
    };

    for (const auto& [ru_type, en_type] : DATA_TYPES) {
        cout << "\nDataset type: " << en_type << " ..." << endl;

        for (int n : SIZES) {
            int runs = (n <= 500) ? 500 : 100;

            double time_sel = 0.0;
            double time_heap = 0.0;
            double time_stl = 0.0;

            OperationStats ops_sel;
            OperationStats ops_heap;

            vector<int> orig(n), a_sel(n), a_heap(n), a_stl(n);

            for (int r = 0; r < runs; ++r) {
                if (en_type == "random") generate_random(orig, rng);
                else if (en_type == "sorted") generate_sorted(orig);
                else generate_reversed(orig);

                a_sel = orig;
                a_heap = orig;
                a_stl = orig;

                // Замер Selection Sort
                auto t1 = high_resolution_clock::now();
                selection_sort(a_sel.data(), n);
                auto t2 = high_resolution_clock::now();
                time_sel += duration<double, micro>(t2 - t1).count();

                // Замер Heap Sort
                auto t3 = high_resolution_clock::now();
                heap_sort(a_heap.data(), n);
                auto t4 = high_resolution_clock::now();
                time_heap += duration<double, micro>(t4 - t3).count();

                // Замер STL
                auto t5 = high_resolution_clock::now();
                stl_heap_sort(a_stl.data(), n);
                auto t6 = high_resolution_clock::now();
                time_stl += duration<double, micro>(t6 - t5).count();
            }

            // Контрольный подсчет операций
            a_sel = orig;
            a_heap = orig;
            selection_sort_counted(a_sel.data(), n, ops_sel);
            heap_sort_counted(a_heap.data(), n, ops_heap);

            double avg_sel = time_sel / runs;
            double avg_heap = time_heap / runs;
            double avg_stl = time_stl / runs;

            // Запись в CSV: числа записываются с запятой, чтобы Excel не превращал их в даты
            csv << ru_type << ";" << n << ";" << runs << ";"
                << to_excel_num(avg_sel, 2) << ";"
                << to_excel_num(avg_heap, 2) << ";"
                << to_excel_num(avg_stl, 2) << ";"
                << ops_sel.comparisons << ";" << ops_sel.swaps << ";"
                << ops_heap.comparisons << ";" << ops_heap.swaps << "\n";
            csv.flush();

            cout << "  N = " << n << " done ("
                 << "Sel: " << fixed << setprecision(2) << avg_sel << " us, "
                 << "Heap: " << avg_heap << " us)" << endl;
        }
    }

    csv.close();
    cout << "\nAll done! Results saved to " << out_path << endl;
    return 0;
}
