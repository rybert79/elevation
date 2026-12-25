#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <thread>
#include <chrono>
#include <cmath>
#include <sstream>
#include <algorithm>

// Tinggi mata ke lantai (meter)
const double TINGGI_MATA = 1.63;

// Sensor gravity - lebih stabil daripada accelerometer mentah (sudah difilter)
// dan tidak kena gimbal lock seperti sensor orientation
const std::string NAMA_SENSOR = "AK09918-gravity";

const double PI_VAL = 3.14159265358979323846;

struct Vektor3 {
    double x = 0, y = 0, z = 0;
};

// Ambil satu bacaan vektor [x, y, z] dari sensor gravity
bool bacaSensorSekali(Vektor3 &v) {
    std::string cmd = "termux-sensor -s \"" + NAMA_SENSOR + "\" -n 1 2>/dev/null";
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return false;

    std::string output;
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
    }
    pclose(pipe);

    size_t pos = output.find("\"values\"");
    if (pos == std::string::npos) return false;

    size_t bracketStart = output.find('[', pos);
    size_t bracketEnd = output.find(']', bracketStart);
    if (bracketStart == std::string::npos || bracketEnd == std::string::npos) return false;

    std::string angka = output.substr(bracketStart + 1, bracketEnd - bracketStart - 1);
    std::replace(angka.begin(), angka.end(), ',', ' ');

    std::istringstream iss(angka);
    if (!(iss >> v.x >> v.y >> v.z)) return false;

    return true;
}

void getar(int durasiMs = 200) {
    std::string cmd = "termux-vibrate -d " + std::to_string(durasiMs) + " > /dev/null 2>&1";
    system(cmd.c_str());
}

// Ambil rata-rata VEKTOR (bukan sudut) selama durasi tertentu
Vektor3 ambilRataRataVektor(int durasiDetik, int &jumlahSampel) {
    double sumX = 0, sumY = 0, sumZ = 0;
    int n = 0;
    auto mulai = std::chrono::steady_clock::now();

    while (std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now() - mulai).count() < durasiDetik * 1000) {
        Vektor3 v;
        if (bacaSensorSekali(v)) {
            sumX += v.x; sumY += v.y; sumZ += v.z;
            n++;
        }
    }

    jumlahSampel = n;
    Vektor3 hasil;
    if (n > 0) {
        hasil.x = sumX / n;
        hasil.y = sumY / n;
        hasil.z = sumZ / n;
    }
    return hasil;
}

// Hitung sudut antara dua vektor pakai dot product - imun dari gimbal lock
double sudutAntaraVektor(const Vektor3 &a, const Vektor3 &b) {
    double dot = a.x * b.x + a.y * b.y + a.z * b.z;
    double magA = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
    double magB = std::sqrt(b.x * b.x + b.y * b.y + b.z * b.z);

    if (magA == 0 || magB == 0) return 0.0;

    double cosSudut = dot / (magA * magB);
    // Clamp biar aman dari floating point error (misal 1.0000001)
    if (cosSudut > 1.0) cosSudut = 1.0;
    if (cosSudut < -1.0) cosSudut = -1.0;

    return std::acos(cosSudut) * 180.0 / PI_VAL;
}

void hitungMundur(int detik, const std::string &pesan) {
    std::cout << "\n" << pesan << "\n";
    for (int i = detik; i > 0; i--) {
        std::cout << i << "...\n" << std::flush;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

int main() {
    std::cout << "=== Alat Ukur Tinggi Bangunan ===\n";
    std::cout << "Posisi HP: landscape, sisi tombol volume di atas.\n";

    hitungMundur(3, "Tahap 1: Pegang HP LEVEL (datar sejajar mata), tunggu getar...");
    getar();
    std::cout << "Mengukur baseline (2 detik)...\n";
    int sampelBaseline;
    Vektor3 vektorBaseline = ambilRataRataVektor(2, sampelBaseline);
    std::cout << "Baseline vektor: (" << vektorBaseline.x << ", "
               << vektorBaseline.y << ", " << vektorBaseline.z << ") [" << sampelBaseline << " sampel]\n";

    if (sampelBaseline == 0) {
        std::cerr << "\nGagal baca sensor. Cek apakah termux-api sudah terpasang dan berjalan.\n";
        return 1;
    }

    hitungMundur(3, "Tahap 2: Sekarang arahkan HP ke PUNCAK bangunan, tunggu getar...");
    getar();
    std::cout << "Mengukur sudut elevasi (5 detik)...\n";
    int sampelTarget;
    Vektor3 vektorTarget = ambilRataRataVektor(5, sampelTarget);
    std::cout << "Target vektor: (" << vektorTarget.x << ", "
               << vektorTarget.y << ", " << vektorTarget.z << ") [" << sampelTarget << " sampel]\n";

    if (sampelTarget == 0) {
        std::cerr << "\nGagal baca sensor di tahap 2.\n";
        return 1;
    }

    double sudutDerajat = sudutAntaraVektor(vektorBaseline, vektorTarget);
    double sudutRadian = sudutDerajat * PI_VAL / 180.0;

    std::cout << "\nSudut elevasi: " << sudutDerajat << " derajat\n";

    double jarak;
    std::cout << "\nMasukkan jarak dari kamu ke bangunan (meter): ";
    std::cin >> jarak;

    double tinggiBangunan = jarak * std::tan(sudutRadian) + TINGGI_MATA;

    std::cout << "\n=== HASIL ===\n";
    std::cout << "Jarak ke bangunan : " << jarak << " m\n";
    std::cout << "Sudut elevasi     : " << sudutDerajat << " derajat\n";
    std::cout << "Tinggi mata        : " << TINGGI_MATA << " m\n";
    std::cout << "Tinggi bangunan   : " << tinggiBangunan << " m\n";

    return 0;
}