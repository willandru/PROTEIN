from collections import Counter
from pathlib import Path
from time import perf_counter

from atomic_species import build_catalog
from atomic_geometry import GeometryCatalog
from atomic_export import export_catalog


BASE_DIRECTORY = Path(
    __file__
).resolve().parent

DATA_DIRECTORY = BASE_DIRECTORY / "data"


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

    electrons = sum(
        row["electrons"]
        for row in species
    )

    vacancies = sum(
        2 - orbital["electrons"]
        for orbital in orbitals
    )

    vertices = sum(
        len(resource["vertices"])
        for resource in resources
    )

    triangles = sum(
        len(resource["indices"])
        for resource in resources
        if resource["primitive"] == "triangles"
    )

    total_size = sum(
        path.stat().st_size
        for path in paths
    )

    print("\n" + "=" * 60)
    print("ATOMIC GRAPHICS CATALOG")
    print("=" * 60)

    print(f"Species:              {len(species)}")
    print(f"Elements:             {len({s['protons'] for s in species})}")
    print(f"Electrons:            {electrons}")
    print(f"Orbitals:             {len(orbitals)}")
    print(f"Vacancies:            {vacancies}")
    print(f"Geometry resources:   {len(resources)}")
    print(f"Stored vertices:      {vertices}")
    print(f"Stored triangles:     {triangles}")

    print("\nGEOMETRY TYPES")

    for name, count in sorted(
        geometry_types.items()
    ):
        print(f"{name:25s} {count:6d}")

    print("\nGRAPHICS PRIMITIVES")

    for name, count in sorted(
        primitives.items()
    ):
        print(f"{name:25s} {count:6d}")

    print("\nOUTPUT FILES")

    for path in paths:
        size = path.stat().st_size / (
            1024 ** 2
        )

        print(f"{path.name:25s} {size:9.3f} MiB")

    print(
        f"{'Total':25s} "
        f"{total_size / 1024 ** 2:9.3f} MiB"
    )

    print(f"\nElapsed: {elapsed:.2f} seconds")
    print("Validation: PASSED")
    print("=" * 60)


def main():
    start = perf_counter()

    print("=" * 60)
    print("PROTEIN - ATOMIC GRAPHICS GENERATOR")
    print("=" * 60)

    geometry = GeometryCatalog()

    species = build_catalog(
        geometry
    )

    print("\nValidating and exporting catalogs...")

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