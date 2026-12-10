#pragma once

#include <string>

struct AtomicSpecies
{
    int species_id = 0;
    std::string name;
    std::string common_name;
    std::string symbol;

    int atomic_number = 0;
    int mass_number = 0;
    int charge = 0;

    int protons = 0;
    int neutrons = 0;
    int electrons = 0;

    double neutral_isotope_mass = 0.0;

    std::string electron_configuration;

    int shell_count = 0;
    int subshell_count = 0;
    int orbital_count = 0;
    int unpaired_electrons = 0;

    std::string electronic_state;
    double electronic_spin = 0.0;

    std::string nuclear_state;
    double nuclear_spin = 0.0;
    bool nuclear_stability = false;
};