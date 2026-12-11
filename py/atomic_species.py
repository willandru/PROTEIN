from functools import lru_cache
import math

from mendeleev import element

from atomic_orbitals import (
    BOHR_RADIUS,
    SUBSHELL_LETTERS,
    ORBITAL_NAMES,
    parse_configuration,
    ionic_configuration,
    complete_configuration,
    effective_charge,
    orbital_occupations,
    radial_properties,
    combined_radial_properties,
    orbital_template
)


SPECIES = (
    (1, 1, 0, "Hidrógeno-1"),
    (1, 1, 1, "Protón"),
    (1, 1, -1, "Hidruro"),
    (1, 2, 0, "Deuterio"),
    (1, 3, 0, "Tritio"),

    (2, 3, 0, "Helio-3"),
    (2, 4, 0, "Helio-4"),

    (3, 7, 0, "Litio-7"),
    (3, 7, 1, "Catión litio"),

    (4, 9, 0, "Berilio-9"),
    (4, 9, 2, "Catión berilio"),

    (5, 11, 0, "Boro-11"),

    (6, 12, 0, "Carbono-12"),
    (6, 12, -1, "Anión carbono"),
    (6, 13, 0, "Carbono-13"),
    (6, 14, 0, "Carbono-14"),

    (7, 14, 0, "Nitrógeno-14"),
    (7, 15, 0, "Nitrógeno-15"),

    (8, 16, 0, "Oxígeno-16"),
    (8, 16, -1, "Anión oxígeno"),
    (8, 17, 0, "Oxígeno-17"),
    (8, 18, 0, "Oxígeno-18"),

    (9, 19, 0, "Flúor-19"),
    (9, 19, -1, "Fluoruro"),

    (10, 20, 0, "Neón-20"),

    (11, 23, 0, "Sodio-23"),
    (11, 23, 1, "Catión sodio"),

    (12, 24, 0, "Magnesio-24"),
    (12, 24, 2, "Catión magnesio"),

    (13, 27, 0, "Aluminio-27"),
    (13, 27, 3, "Catión aluminio"),

    (14, 28, 0, "Silicio-28"),

    (15, 31, 0, "Fósforo-31"),
    (15, 31, -1, "Anión fósforo"),

    (16, 32, 0, "Azufre-32"),
    (16, 32, -1, "Anión azufre"),
    (16, 34, 0, "Azufre-34"),

    (17, 35, 0, "Cloro-35"),
    (17, 35, -1, "Cloruro"),
    (17, 37, 0, "Cloro-37"),

    (18, 40, 0, "Argón-40"),

    (19, 39, 0, "Potasio-39"),
    (19, 39, 1, "Catión potasio"),

    (20, 40, 0, "Calcio-40"),
    (20, 40, 2, "Catión calcio"),

    (24, 52, 0, "Cromo-52"),
    (24, 52, 2, "Cromo II"),
    (24, 52, 3, "Cromo III"),

    (25, 55, 0, "Manganeso-55"),
    (25, 55, 2, "Manganeso II"),
    (25, 55, 3, "Manganeso III"),

    (26, 56, 0, "Hierro-56"),
    (26, 56, 2, "Ion ferroso"),
    (26, 56, 3, "Ion férrico"),

    (27, 59, 0, "Cobalto-59"),
    (27, 59, 2, "Cobalto II"),
    (27, 59, 3, "Cobalto III"),

    (28, 58, 0, "Níquel-58"),
    (28, 58, 2, "Níquel II"),

    (29, 63, 0, "Cobre-63"),
    (29, 63, 1, "Ion cuproso"),
    (29, 63, 2, "Ion cúprico"),

    (30, 64, 0, "Zinc-64"),
    (30, 64, 2, "Catión zinc"),

    (34, 80, 0, "Selenio-80"),
    (34, 80, -1, "Anión selenio"),

    (35, 79, 0, "Bromo-79"),
    (35, 79, -1, "Bromuro"),

    (53, 127, 0, "Yodo-127"),
    (53, 127, -1, "Yoduro")
)


CONFIGURATION_OVERRIDES = {
    (24, 0): "[Ar] 3d5 4s1",
    (24, 2): "[Ar] 3d4",
    (24, 3): "[Ar] 3d3",

    (25, 2): "[Ar] 3d5",
    (25, 3): "[Ar] 3d4",

    (26, 2): "[Ar] 3d6",
    (26, 3): "[Ar] 3d5",

    (27, 2): "[Ar] 3d7",
    (27, 3): "[Ar] 3d6",

    (28, 2): "[Ar] 3d8",

    (29, 0): "[Ar] 3d10 4s1",
    (29, 1): "[Ar] 3d10",
    (29, 2): "[Ar] 3d9",

    (30, 2): "[Ar] 3d10"
}


@lru_cache(maxsize=None)
def get_element(z):
    return element(z)


@lru_cache(maxsize=None)
def get_neutral_configuration(z):
    override = CONFIGURATION_OVERRIDES.get(
        (z, 0)
    )

    if override is not None:
        configuration = parse_configuration(
            override
        )

    else:
        configuration = parse_configuration(
            get_element(z).econf
        )

    if sum(configuration.values()) != z:
        raise ValueError(
            f"Invalid neutral configuration: Z={z}"
        )

    return configuration


@lru_cache(maxsize=None)
def get_configuration(z, charge):
    neutral = get_neutral_configuration(z)

    override = CONFIGURATION_OVERRIDES.get(
        (z, charge)
    )

    if charge == 0:
        configuration = dict(neutral)

    elif override is not None:
        configuration = parse_configuration(
            override
        )

    else:
        configuration = ionic_configuration(
            neutral,
            charge
        )

    configuration = complete_configuration(
        configuration,
        neutral
    )

    expected = z - charge
    actual = sum(configuration.values())

    if actual != expected:
        raise ValueError(
            f"Configuration mismatch: Z={z}, "
            f"charge={charge}, "
            f"expected={expected}, actual={actual}"
        )

    if not set(neutral).issubset(configuration):
        raise ValueError(
            f"Missing reference subshells: "
            f"Z={z}, charge={charge}"
        )

    return configuration


def nuclear_radius(z, a):
    hydrogen_radii = {
        1: 0.840,
        2: 2.127,
        3: 1.759
    }

    if z == 1 and a in hydrogen_radii:
        return hydrogen_radii[a] * 1e-5

    return (
        math.sqrt(3.0 / 5.0)
        * 1.2
        * a ** (1.0 / 3.0)
        * 1e-5
    )


def convert_radius(value):
    if value is None:
        return None

    value = float(value)

    if not math.isfinite(value) or value <= 0:
        return None

    return value * 0.01


def chemical_radii(z, charge):
    if charge != 0:
        return None, None

    data = get_element(z)

    covalent = convert_radius(
        data.covalent_radius_cordero
    )

    vdw = convert_radius(
        data.vdw_radius
    )

    return covalent, vdw


def species_symbol(symbol, a, charge):
    result = f"{a}{symbol}"

    if charge > 0:
        magnitude = str(charge) if charge > 1 else ""
        result += magnitude + "+"

    elif charge < 0:
        magnitude = str(-charge) if charge < -1 else ""
        result += magnitude + "-"

    return result


def build_orbitals(z, configuration, geometry):
    result = []

    for (n, l), occupation in configuration.items():
        zeff = effective_charge(
            z,
            configuration,
            n,
            l
        )

        scale = BOHR_RADIUS / zeff

        radii = radial_properties(
            n,
            l,
            scale
        )

        occupations = orbital_occupations(
            l,
            occupation
        )

        for index, electrons in enumerate(occupations):
            template, rotation = orbital_template(
                l,
                index
            )

            surface_id = geometry.orbital_surface(
                n,
                l,
                template
            )

            cloud_id = geometry.orbital_cloud(
                n,
                l,
                template
            )

            markers_id = geometry.orbital_markers(
                n,
                l,
                template
            )

            result.append({
                "n": n,
                "l": l,
                "index": index,
                "type": ORBITAL_NAMES[l][index],
                "electrons": electrons,
                "scale": scale,
                "rotation": rotation.tolist(),
                "radii": radii,
                "surface_id": surface_id,
                "cloud_id": cloud_id,
                "markers_id": markers_id
            })

    return result


def build_subshells(orbitals):
    groups = {}

    for index, orbital in enumerate(orbitals):
        key = (
            orbital["n"],
            orbital["l"]
        )

        groups.setdefault(
            key,
            []
        ).append(index)

    result = []

    for (n, l), indices in sorted(groups.items()):
        components = [
            orbitals[index]
            for index in indices
        ]

        result.append({
            "n": n,
            "l": l,
            "type": f"{n}{SUBSHELL_LETTERS[l]}",
            "electrons": sum(
                item["electrons"]
                for item in components
            ),
            "radii": components[0]["radii"],
            "orbital_indices": indices
        })

    return result


def build_shells(orbitals, subshells):
    groups = {}

    for index, subshell in enumerate(subshells):
        n = subshell["n"]

        groups.setdefault(
            n,
            []
        ).append(index)

    result = []

    for n, indices in sorted(groups.items()):
        components = [
            orbital
            for orbital in orbitals
            if orbital["n"] == n
        ]

        result.append({
            "n": n,
            "electrons": sum(
                orbital["electrons"]
                for orbital in components
            ),
            "radii": combined_radial_properties(
                components,
                include_empty=True
            ),
            "subshell_indices": indices
        })

    return result


def build_species(species_id, definition, geometry):
    z, a, charge, name = definition

    if z <= 0 or a < z or z - charge < 0:
        raise ValueError(
            f"Invalid species: {definition}"
        )

    data = get_element(z)

    configuration = get_configuration(
        z,
        charge
    )

    orbitals = build_orbitals(
        z,
        configuration,
        geometry
    )

    subshells = build_subshells(
        orbitals
    )

    shells = build_shells(
        orbitals,
        subshells
    )

    electronic_radii = combined_radial_properties(
        orbitals,
        include_empty=False
    )

    covalent, vdw = chemical_radii(
        z,
        charge
    )

    radius = nuclear_radius(
        z,
        a
    )

    nuclear_id = geometry.nuclear_markers(
        z,
        a - z
    )

    density_id = geometry.total_density(
        orbitals
    )

    return {
        "species_id": species_id,
        "name": name,
        "symbol": species_symbol(
            data.symbol,
            a,
            charge
        ),
        "protons": z,
        "neutrons": a - z,
        "electrons": z - charge,
        "nuclear_radius": radius,
        "atomic_radius": electronic_radii["r95"],
        "covalent_radius": covalent,
        "vdw_radius": vdw,
        "shells": shells,
        "subshells": subshells,
        "orbitals": orbitals,
        "nuclear_geometry_id": nuclear_id,
        "density_geometry_id": density_id
    }


def build_catalog(geometry):
    result = []

    for index, definition in enumerate(
        SPECIES,
        start=1
    ):
        print(
            f"[{index:02d}/{len(SPECIES)}] "
            f"{definition[3]}",
            flush=True
        )

        species = build_species(
            index,
            definition,
            geometry
        )

        result.append(species)

    return result