import csv
import os
import re
import subprocess
import matplotlib.pyplot as plt

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
EXE_PATH = os.path.join(SCRIPT_DIR, "pi_calc.exe")

N_VALUES = [100_000_000, 1_000_000_000, 3_000_000_000]
THREAD_COUNTS = list(range(1, 51))
CSV_FILE = os.path.join(SCRIPT_DIR, "wyniki_pi.csv")
PLOT_FILE = os.path.join(SCRIPT_DIR, "wykres_pi.png")


def run_benchmark():
    if not os.path.exists(EXE_PATH):
        raise FileNotFoundError(f"Nie znaleziono pliku wykonywalnego: {EXE_PATH}")

    results = {n: [] for n in N_VALUES}
    all_rows = []

    for n in N_VALUES:
        print(f"\n=== Start testow dla N = {n:,} ===".replace(",", " "))
        for t in THREAD_COUNTS:
            proc = subprocess.run(
                [EXE_PATH, str(n), str(t)],
                capture_output=True,
                text=True,
                encoding="utf-8",
                check=True,
            )

            pi_match = re.search(r"PI\s*=\s*([0-9.]+)", proc.stdout)
            time_match = re.search(r"Czas\s*=\s*([0-9.]+)\s*s", proc.stdout)

            if not pi_match or not time_match:
                raise RuntimeError(
                    f"Nie udalo sie odczytac wyniku dla N={n}, T={t}:\n{proc.stdout}"
                )

            pi_val = float(pi_match.group(1))
            elapsed = float(time_match.group(1))

            results[n].append((t, elapsed, pi_val))
            all_rows.append([n, t, f"{pi_val:.15f}", f"{elapsed:.6f}"])
            print(f"N={n:>10} | Watki={t:>2} | Czas={elapsed:>8.4f} s | PI={pi_val:.12f}")

    # Zapis do CSV (przyda sie do tabelek w LaTeXu)
    with open(CSV_FILE, mode="w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow(["N", "Watki", "PI", "Czas_s"])
        writer.writerows(all_rows)
    print(f"\nZapisano wyniki do: {CSV_FILE}")

    # Podsumowanie najlepszych czasow
    print("\n=== Najkrotsze czasy ===")
    for n in N_VALUES:
        best_t, best_time, best_pi = min(results[n], key=lambda item: item[1])
        print(
            f"N = {n:>10}: minimum {best_time:.4f} s przy {best_t} watkach (PI = {best_pi:.12f})"
        )

    # Wykres: os X = watki, os Y = czas, 3 linie
    plt.figure(figsize=(10, 6))
    for n in N_VALUES:
        xs = [item[0] for item in results[n]]
        ys = [item[1] for item in results[n]]
        label = f"N = {n:,}".replace(",", " ")
        plt.plot(xs, ys, marker="o", markersize=3, linewidth=1.8, label=label)

    plt.title("Czas obliczania liczby PI w zależności od liczby wątków")
    plt.xlabel("Liczba wątków")
    plt.ylabel("Czas wykonania [s]")
    plt.xlim(1, 50)
    plt.xticks([1] + list(range(5, 51, 5)))
    plt.grid(True, linestyle="--", alpha=0.6)
    plt.legend()
    plt.tight_layout()
    plt.savefig(PLOT_FILE, dpi=300)
    print(f"Zapisano wykres do: {PLOT_FILE}")
    plt.show()


if __name__ == "__main__":
    run_benchmark()