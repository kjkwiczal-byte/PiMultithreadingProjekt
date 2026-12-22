/**
 * @file main.cpp
 * @brief Program obliczajacy przyblizona wartosc liczby PI metoda calkowania
 *        numerycznego z uzyciem wielowatkowosci (std::thread) i wyrazen lambda.
 *
 * Obliczana calka oznaczona:
 * PI = calka od 0 do 1 z funkcji f(x) = 4 / (1 + x^2) dx
 */

#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <iomanip>
#include <string>
#include <numeric>
#include <stdexcept>
#include <limits>

/**
 * @brief Wyznacza przyblizona wartosc PI metoda prostokatow (punkt srodkowy)
 *        rownolegle na zadanej liczbie watkow.
 *
 * @param numIntervals Liczba podprzedzialow calkowania (N).
 * @param numThreads Liczba watkow roboczych.
 * @param outDuration Referencja do zmiennej, w ktorej zapisany zostanie czas obliczen (w sekundach).
 * @return Przyblizona wartosc liczby PI.
 */
double calculatePi(unsigned long long numIntervals, unsigned int numThreads, double& outDuration) {
    const double step = 1.0 / static_cast<double>(numIntervals);
    std::vector<double> partialSums(numThreads, 0.0);
    std::vector<std::thread> threads;
    threads.reserve(numThreads);

    const unsigned long long chunkSize = numIntervals / numThreads;
    const unsigned long long remainder = numIntervals % numThreads;

    auto startTime = std::chrono::steady_clock::now();

    unsigned long long currentStart = 0;
    for (unsigned int t = 0; t < numThreads; ++t) {
        // Pierwsze 'remainder' watkow otrzymuje po 1 dodatkowym podprzedziale
        unsigned long long currentEnd = currentStart + chunkSize +
            (static_cast<unsigned long long>(t) < remainder ? 1 : 0);

        // Wyrazenie lambda liczace swoj fragment calki do zmiennej lokalnej
        auto worker = [&partialSums, t, currentStart, currentEnd, step]() {
            double localSum = 0.0;
            for (unsigned long long i = currentStart; i < currentEnd; ++i) {
                double x = (static_cast<double>(i) + 0.5) * step;
                localSum += 4.0 / (1.0 + x * x);
            }
            partialSums[t] = localSum;
        };

        threads.emplace_back(worker);
        currentStart = currentEnd;
    }

    // Oczekiwanie na zakonczenie pracy wszystkich watkow
    for (auto& th : threads) {
        if (th.joinable()) {
            th.join();
        }
    }

    double totalSum = std::accumulate(partialSums.begin(), partialSums.end(), 0.0);
    double pi = totalSum * step;

    auto endTime = std::chrono::steady_clock::now();
    std::chrono::duration<double> elapsed = endTime - startTime;
    outDuration = elapsed.count();

    return pi;
}

/**
 * @brief Punkt wejscia programu.
 *
 * Obsluguje argumenty wiersza polecen:
 *   program.exe <liczba_podzialow> <liczba_watkow>
 * oraz tryb interaktywny przy braku argumentow.
 *
 * @param argc Liczba argumentow wywolania.
 * @param argv Tablica argumentow wywolania.
 * @return 0 w przypadku sukcesu, 1 w przypadku bledu danych wejsciowych.
 */
int main(int argc, char* argv[]) {
    unsigned long long numIntervals = 0;
    unsigned int numThreads = 0;

    if (argc == 3) {
        try {
            std::string argN(argv[1]);
            std::string argT(argv[2]);
            if (argN.empty() || argT.empty() || argN[0] == '-' || argT[0] == '-') {
                std::cerr << "Blad: wartosci musza byc liczbami dodatnimi.\n";
                return 1;
            }
            numIntervals = std::stoull(argN);
            unsigned long parsedThreads = std::stoul(argT);
            if (parsedThreads > std::numeric_limits<unsigned int>::max()) {
                std::cerr << "Blad: liczba watkow jest zbyt duza.\n";
                return 1;
            }
            numThreads = static_cast<unsigned int>(parsedThreads);
        } catch (const std::exception&) {
            std::cerr << "Blad: nieprawidlowe argumenty wiersza polecen.\n";
            return 1;
        }
    } else if (argc == 1) {
        long long inputIntervals = 0;
        long long inputThreads = 0;

        std::cout << "Podaj liczbe podprzedzialow (np. 100000000): ";
        if (!(std::cin >> inputIntervals) || inputIntervals <= 0) {
            std::cerr << "Blad: nieprawidlowa liczba podprzedzialow.\n";
            return 1;
        }
        std::cout << "Podaj liczbe watkow (np. 4): ";
        if (!(std::cin >> inputThreads) || inputThreads <= 0 ||
            inputThreads > std::numeric_limits<unsigned int>::max()) {
            std::cerr << "Blad: nieprawidlowa liczba watkow.\n";
            return 1;
        }
        numIntervals = static_cast<unsigned long long>(inputIntervals);
        numThreads = static_cast<unsigned int>(inputThreads);
    } else {
        std::cerr << "Uzycie: " << argv[0] << " [liczba_podzialow liczba_watkow]\n";
        return 1;
    }

    if (numIntervals == 0 || numThreads == 0) {
        std::cerr << "Blad: liczba podprzedzialow i liczba watkow musza byc wieksze od 0.\n";
        return 1;
    }

    double durationSeconds = 0.0;
    double pi = calculatePi(numIntervals, numThreads, durationSeconds);

    std::cout << std::fixed << std::setprecision(15);
    std::cout << "PI = " << pi << "\n";
    std::cout << std::setprecision(6);
    std::cout << "Czas = " << durationSeconds << " s\n";
    std::cout << "Podzialy = " << numIntervals << ", Watki = " << numThreads << "\n";

    return 0;
}