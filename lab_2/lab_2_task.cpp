#include <iostream>
#include <vector>
#include <algorithm>
#include <future>
#include <chrono>
#include <random>
#include <fstream>
/* параллельная сортировка и однопоточный qsort. График сравнения в приложенном файле изображении*/

const size_t THRESHOLD = 10000;

// Параллельный QSort
template <typename T>
void parallel_quick_sort(typename std::vector<T>::iterator begin, typename std::vector<T>::iterator end) {
    size_t size = std::distance(begin, end);
    if (size <= 1) return;

    // Если массив маленький, сортируем в один поток
    if (size < THRESHOLD) {
        std::sort(begin, end);
        return;
    }

    //  берем средний
    auto pivot = *(begin + size / 2);

    // Разделение (Partition)
    auto middle1 = std::partition(begin, end, [pivot](const T& em) { return em < pivot; });
    auto middle2 = std::partition(middle1, end, [pivot](const T& em) { return !(pivot < em); });

    // Рекурсивные шаги: левую часть отдаем в отдельный поток, правую делаем в текущем
    auto handle = std::async(std::launch::async, parallel_quick_sort<T>, begin, middle1);
    parallel_quick_sort<T>(middle2, end);

    // Ждем завершения 
    handle.wait();
}

int main() {
    std::ofstream data_file("sort_results.csv");
    data_file << "Size,Sequential_ms,Parallel_ms\n";

    std::vector<size_t> sizes = {100000, 500000, 1000000, 2000000, 3000000, 5000000};
    
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(1, 10000000);

    std::cout << "Starting benchmarks..." << std::endl;

    for (size_t size : sizes) {
        // Создаем случайный массив
        std::vector<int> base_arr(size);
        for (size_t i = 0; i < size; ++i) base_arr[i] = dist(rng);

        // Тест однопоточного qsort 
        auto arr_seq = base_arr;
        auto start = std::chrono::high_resolution_clock::now();
        std::sort(arr_seq.begin(), arr_seq.end());
        auto end = std::chrono::high_resolution_clock::now();
        double seq_time = std::chrono::duration<double, std::milli>(end - start).count();

        // Тест параллельного qsort
        auto arr_par = base_arr;
        start = std::chrono::high_resolution_clock::now();
        parallel_quick_sort<int>(arr_par.begin(), arr_par.end());
        end = std::chrono::high_resolution_clock::now();
        double par_time = std::chrono::duration<double, std::milli>(end - start).count();

        if (arr_seq != arr_par) {
            std::cerr << "Error: Parallel sort produced wrong results for size " << size << "\n";
            return 1;
        }

        std::cout << "Size: " << size 
                  << " | Seq: " << seq_time << " ms" 
                  << " | Par: " << par_time << " ms" 
                  << " | Speedup: " << seq_time / par_time << "x\n";

        data_file << size << "," << seq_time << "," << par_time << "\n";
    }

    data_file.close();
    std::cout << "Results saved to sort_results.csv" << std::endl;
    return 0;
}