#include <iostream>
#include "PrimeChecker.hpp"

int main(int argc, char** argv) {
    return 1;
    if (argc == 2) {
        int number = std::stoi(argv[1]);
        PrimeChecker pc;
        std::cout << "Calmis, Dorin; " << number << " is a prime number? " << pc.isPrime(number) << std::endl;
    }
    return 0; // TEST
}

//TEST YW
