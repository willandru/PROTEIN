from collections import Counter
from pathlib import Path
from time import perf_counter

import math
import numpy as np

from atomic_electronic import get_configuration

from atomic_orbitals import (
    BOHR_RADIUS,
    radial_properties,
    radial_distribution,
    evaluate_wavefunction
)

from atomic_fields import (
    ElectronicDensity,
    ElectrostaticPotential,
    COULOMB_CONSTANT,
    compact_profile,
    build_compact_fields
)

from atomic_geometry import GeometryCatalog
from atomic_species import build_catalog
from atomic_export import export_catalog


BASE_DIRECTORY = Path(__file__).resolve().parent
DATA_DIRECTORY = BASE_DIRECTORY / "data"

PREVIOUS_FIELD_SAMPLES = 3_670_016
PREVIOUS_TOTAL_SIZE_MIB = 59.949


def verify(condition, message):
    if not condition:
        raise RuntimeError(message)


def check_radial_distributions():
    for n in range(1, 6):
        for l in range(min(n, 4)):
            radius, cumulative = radial_distribution(
                n, l
            )

            verify(
                np.all(np.diff(radius) > 0),
                "Invalid radial coordinates"
            )

            verify(
                np.all(np.diff(cumulative) >= 0),
                "Nonmonotonic radial distribution"
            )

            verify(
                abs(cumulative[-1] - 1.0) < 1e-10,
                "Radial normalization failure"
            )

    print("Radial distributions: PASSED")


def check_hydrogen():
    hydrogen = radial_properties(
        1, 0, BOHR_RADIUS
    )

    verify(
        math.isclose(
            hydrogen["mean"],
            1.5 * BOHR_RADIUS,
            rel_tol=1e-10
        ),
        "Hydrogen mean radius failure"
    )

    verify(
        math.isclose(
            hydrogen["rms"],
            math.sqrt(3.0) * BOHR_RADIUS,
            rel_tol=1e-10
        ),
        "Hydrogen RMS radius failure"
    )

    print("Hydrogen radial properties: PASSED")

    psi = evaluate_wavefunction(
        1, 0, 0,
        0.0, 0.0, 0.0,
        scale=BOHR_RADIUS
    )

    expected = (
        1.0
        / math.sqrt(
            math.pi * BOHR_RADIUS ** 3
        )
    )

    verify(
        math.isclose(
            float(psi),
            expected,
            rel_tol=1e-10
        ),
        "Hydrogen wavefunction failure"
    )

    print("Hydrogen wavefunction: PASSED")


def check_ionic_configurations():
    configurations = (
        (11, 0, (3, 0), 1),
        (11, 1, (3, 0), 0),

        (19, 0, (4, 0), 1),
        (19, 1, (4, 0), 0),

        (20, 0, (4, 0), 2),
        (20, 2, (4, 0), 0),

        (29, 0, (4, 0), 1),
        (29, 1, (4, 0), 0),
        (29, 2, (3, 2), 9)
    )

    for z, charge, subshell, expected in configurations:
        configuration = get_configuration(
            z, charge
        )

        verify(
            configuration.get(subshell, 0)
            == expected,
            f"Configuration failure: Z={z}, q={charge}"
        )

    print("Ion configurations: PASSED")


def hydrogen_orbitals():
    return [{
        "n": 1,
        "l": 0,
        "index": 0,
        "electrons": 1,
        "scale": BOHR_RADIUS
    }]


def check_electrostatic_potential():
    proton = ElectrostaticPotential(
        1,
        ElectronicDensity([])
    )

    verify(
        math.isclose(
            float(proton(1.0, 0.0, 0.0)),
            COULOMB_CONSTANT,
            rel_tol=1e-10
        ),
        "Proton potential failure"
    )

    print("Proton electrostatic potential: PASSED")

    density = ElectronicDensity(
        hydrogen_orbitals()
    )

    potential = ElectrostaticPotential(
        1, density
    )

    radius = np.array([
        0.1,
        0.25,
        0.5,
        1.0,
        2.0
    ])

    analytical = (
        COULOMB_CONSTANT
        * np.exp(-2 * radius / BOHR_RADIUS)
        * (
            1.0 / radius
            + 1.0 / BOHR_RADIUS
        )
    )

    numerical = potential(
        radius,
        np.zeros_like(radius),
        np.zeros_like(radius)
    )

    verify(
        np.allclose(
            numerical,
            analytical,
            rtol=0.005,
            atol=0.001
        ),
        "Hydrogen electrostatic potential failure"
    )

    print("Hydrogen electrostatic potential: PASSED")


def check_profile_compaction():
    radius = np.linspace(
        0.0, 10.0, 8193
    )

    values = np.exp(-radius)

    profile = compact_profile(
        radius, values
    )

    reconstructed = np.interp(
        radius,
        profile["radius"],
        profile["values"]
    )

    verify(
        np.allclose(
            reconstructed,
            values,
            rtol=0.002,
            atol=1e-8
        ),
        "Compact profile interpolation failure"
    )

    verify(
        profile["stored_samples"]
        < profile["reference_samples"],
        "Profile compaction failure"
    )

    print("Adaptive radial profiles: PASSED")


def check_compact_fields():
    hydrogen = build_compact_fields(
        1, hydrogen_orbitals()
    )

    verify(
        hydrogen["spherical"],
        "Hydrogen symmetry failure"
    )

    verify(
        len(hydrogen["density_terms"]) == 1
        and len(
            hydrogen["electronic_potential_terms"]
        ) == 1,
        "Hydrogen harmonic decomposition failure"
    )

    proton = build_compact_fields(1, [])

    verify(
        not proton["density_terms"]
        and not proton["electronic_potential_terms"]
        and proton["net_charge"] == 1,
        "Electronless field failure"
    )

    print("Compact atomic fields: PASSED")


def run_numerical_checks():
    print("\nNUMERICAL CHECKS")

    check_radial_distributions()
    check_hydrogen()
    check_ionic_configurations()
    check_electrostatic_potential()
    check_profile_compaction()
    check_compact_fields()


def field_statistics(resources):
    fields = [
        resource["parameters"]
        for resource in resources
        if resource["primitive"] == "radial_harmonics"
    ]

    density_profiles = [
        term
        for field in fields
        for term in field["density_terms"]
    ]

    potential_profiles = [
        term
        for field in fields
        for term in field["electronic_potential_terms"]
    ]

    profiles = density_profiles + potential_profiles

    stored_samples = sum(
        profile["stored_samples"]
        for profile in profiles
    )

    reference_samples = sum(
        profile["reference_samples"]
        for profile in profiles
    )

    stored_coordinates = sum(
        len(profile["radius"])
        for profile in profiles
    )

    stored_values = sum(
        len(profile["values"])
        for profile in profiles
    )

    maximum_error = max(
        (
            profile["maximum_normalized_error"]
            for profile in profiles
        ),
        default=0.0
    )

    return {
        "resources": len(fields),
        "spherical": sum(
            field["spherical"]
            for field in fields
        ),
        "anisotropic": sum(
            not field["spherical"]
            for field in fields
        ),
        "density_profiles": len(density_profiles),
        "potential_profiles": len(potential_profiles),
        "profiles": len(profiles),
        "stored_samples": stored_samples,
        "reference_samples": reference_samples,
        "stored_coordinates": stored_coordinates,
        "stored_values": stored_values,
        "stored_scalars": (
            stored_coordinates + stored_values
        ),
        "maximum_normalized_error": maximum_error
    }


def print_field_statistics(resources):
    stats = field_statistics(resources)

    print("\nCOMPACT SCALAR FIELDS")

    print(
        f"Field resources:         "
        f"{stats['resources']:,}"
    )

    print(
        f"Spherical fields:        "
        f"{stats['spherical']:,}"
    )

    print(
        f"Anisotropic fields:      "
        f"{stats['anisotropic']:,}"
    )

    print(
        f"Density profiles:        "
        f"{stats['density_profiles']:,}"
    )

    print(
        f"Potential profiles:      "
        f"{stats['potential_profiles']:,}"
    )

    print(
        f"Reference samples:       "
        f"{stats['reference_samples']:,}"
    )

    print(
        f"Stored radial samples:   "
        f"{stats['stored_samples']:,}"
    )

    print(
        f"Stored coordinates:      "
        f"{stats['stored_coordinates']:,}"
    )

    print(
        f"Stored field values:     "
        f"{stats['stored_values']:,}"
    )

    print(
        f"Total stored scalars:    "
        f"{stats['stored_scalars']:,}"
    )

    if stats["reference_samples"] > 0:
        reduction = 100.0 * (
            1.0
            - stats["stored_samples"]
            / stats["reference_samples"]
        )

        print(
            f"Profile sample reduction: "
            f"{reduction:.2f}%"
        )

    previous_reduction = 100.0 * (
        1.0
        - stats["stored_scalars"]
        / PREVIOUS_FIELD_SAMPLES
    )

    print(
        f"Previous field scalars:  "
        f"{PREVIOUS_FIELD_SAMPLES:,}"
    )

    print(
        f"Scalar count reduction:  "
        f"{previous_reduction:.2f}%"
    )

    print(
        f"Max tolerance utilization: "
        f"{stats['maximum_normalized_error'] * 100:.2f}%"
    )


def print_statistics(species, resources, paths, elapsed):
    geometry_types = Counter(
        resource["type"]
        for resource in resources
    )

    primitives = Counter(
        resource["primitive"]
        for resource in resources
    )

    orbitals = [
        orbital
        for row in species
        for orbital in row["orbitals"]
    ]

    shells = [
        shell
        for row in species
        for shell in row["shells"]
    ]

    vertices = sum(
        len(resource["vertices"])
        for resource in resources
    )

    triangles = sum(
        len(resource["indices"])
        for resource in resources
        if resource["primitive"] == "triangles"
    )

    neutral = sum(
        row["protons"] == row["electrons"]
        for row in species
    )

    cations = sum(
        row["protons"] > row["electrons"]
        for row in species
    )

    anions = sum(
        row["protons"] < row["electrons"]
        for row in species
    )

    statistics = (
        ("Species", len(species)),
        ("Elements", len({s["protons"] for s in species})),
        ("Neutral species", neutral),
        ("Cations", cations),
        ("Anions", anions),
        ("Protons", sum(s["protons"] for s in species)),
        ("Neutrons", sum(s["neutrons"] for s in species)),
        ("Electrons", sum(s["electrons"] for s in species)),
        ("Shells", len(shells)),
        (
            "Occupied shells",
            sum(s["electrons"] > 0 for s in shells)
        ),
        (
            "Subshells",
            sum(len(s["subshells"]) for s in species)
        ),
        ("Orbitals", len(orbitals)),
        (
            "Occupied orbitals",
            sum(o["electrons"] > 0 for o in orbitals)
        ),
        (
            "Empty orbitals",
            sum(o["electrons"] == 0 for o in orbitals)
        ),
        (
            "Vacancies",
            sum(2 - o["electrons"] for o in orbitals)
        ),
        ("Geometry resources", len(resources)),
        ("Stored vertices", vertices),
        ("Stored triangles", triangles)
    )

    print("\n" + "=" * 64)
    print("ATOMIC GRAPHICS CATALOG")
    print("=" * 64)

    for name, value in statistics:
        print(f"{name:25s} {value:12,}")

    print("\nGEOMETRY TYPES")

    for name, count in sorted(geometry_types.items()):
        print(f"{name:28s} {count:8d}")

    print("\nGRAPHICS PRIMITIVES")

    for name, count in sorted(primitives.items()):
        print(f"{name:28s} {count:8d}")

    print_field_statistics(resources)

    print("\nOUTPUT FILES")

    total_size = 0

    for path in paths:
        size = path.stat().st_size
        total_size += size

        print(
            f"{path.name:28s} "
            f"{size / 1024 ** 2:9.3f} MiB"
        )

    total_mib = total_size / 1024 ** 2

    reduction = 100.0 * (
        1.0
        - total_mib / PREVIOUS_TOTAL_SIZE_MIB
    )

    print(
        f"{'Total':28s} "
        f"{total_mib:9.3f} MiB"
    )

    print(
        f"{'Previous total':28s} "
        f"{PREVIOUS_TOTAL_SIZE_MIB:9.3f} MiB"
    )

    print(
        f"{'Storage reduction':28s} "
        f"{reduction:9.2f}%"
    )

    print(f"\nElapsed: {elapsed:.2f} seconds")
    print("Validation: PASSED")
    print("=" * 64)


def main():
    start = perf_counter()

    print("=" * 64)
    print("PROTEIN - ATOMIC GRAPHICS GENERATOR")
    print("=" * 64)

    run_numerical_checks()

    print("\nBUILDING ATOMIC CATALOG\n")

    geometry = GeometryCatalog()

    species = build_catalog(geometry)

    print("\nVALIDATING AND EXPORTING")

    paths = export_catalog(
        DATA_DIRECTORY,
        species,
        geometry.resources
    )

    elapsed = perf_counter() - start

    print_statistics(
        species,
        geometry.resources,
        paths,
        elapsed
    )


if __name__ == "__main__":
    main()