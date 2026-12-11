import math

from atomic_electronic import (
    SUBSHELL_LETTERS,
    ORBITAL_NAMES,
    get_element,
    get_configuration,
    effective_charge,
    orbital_occupations
)

from atomic_orbitals import (
    BOHR_RADIUS,
    radial_properties,
    combined_radial_properties,
    orbital_template
)

from atomic_clouds import POINTS_PER_ELECTRON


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

    return (
        convert_radius(data.covalent_radius_cordero),
        convert_radius(data.vdw_radius)
    )


def species_symbol(symbol, a, charge):
    result = f"{a}{symbol}"

    if charge != 0:
        magnitude = (
            str(abs(charge))
            if abs(charge) > 1
            else ""
        )

        sign = "+" if charge > 0 else "-"

        result += magnitude + sign

    return result


def build_orbitals(z, configuration, geometry):
    result = []

    for (n, l), occupation in configuration.items():
        zeff = effective_charge(
            z, configuration, n, l
        )

        scale = BOHR_RADIUS / zeff

        radii = radial_properties(n, l, scale)

        occupations = orbital_occupations(
            l, occupation
        )

        for index, electrons in enumerate(occupations):
            template, rotation = orbital_template(
                l, index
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
                "radial_nodes": n - l - 1,
                "angular_nodes": l,
                "surface_id": geometry.orbital_surface(
                    n, l, template
                ),
                "cloud_id": geometry.orbital_cloud(
                    n, l, template
                ),
                "cloud_points": (
                    electrons * POINTS_PER_ELECTRON
                ),
                "markers_id": geometry.orbital_markers(
                    n, l, template
                )
            })

    return result


def build_subshells(orbitals):
    groups = {}

    for index, orbital in enumerate(orbitals):
        key = (orbital["n"], orbital["l"])

        groups.setdefault(key, []).append(index)

    result = []

    for (n, l), indices in sorted(groups.items()):
        components = [
            orbitals[index]
            for index in indices
        ]

        electrons = sum(
            orbital["electrons"]
            for orbital in components
        )

        result.append({
            "n": n,
            "l": l,
            "type": f"{n}{SUBSHELL_LETTERS[l]}",
            "electrons": electrons,
            "capacity": 2 * (2 * l + 1),
            "radii": combined_radial_properties(
                components
            ),
            "orbital_indices": indices
        })

    return result


def build_shells(orbitals, subshells):
    groups = {}

    for index, subshell in enumerate(subshells):
        groups.setdefault(
            subshell["n"], []
        ).append(index)

    outermost = max(
        (
            orbital["n"]
            for orbital in orbitals
            if orbital["electrons"] > 0
        ),
        default=None
    )

    result = []

    for n, indices in sorted(groups.items()):
        orbital_indices = [
            index
            for subshell_index in indices
            for index in subshells[
                subshell_index
            ]["orbital_indices"]
        ]

        components = [
            orbitals[index]
            for index in orbital_indices
        ]

        electrons = sum(
            orbital["electrons"]
            for orbital in components
        )

        result.append({
            "n": n,
            "electrons": electrons,
            "capacity": 2 * n * n,
            "outermost_occupied": (
                electrons > 0
                and n == outermost
            ),
            "radii": combined_radial_properties(
                components
            ),
            "subshell_indices": indices,
            "orbital_indices": orbital_indices
        })

    return result


def build_species(species_id, definition, geometry):
    z, a, charge, name = definition

    if z <= 0 or a < z or z - charge < 0:
        raise ValueError(
            f"Invalid species: {definition}"
        )

    element = get_element(z)

    configuration = get_configuration(z, charge)

    orbitals = build_orbitals(
        z, configuration, geometry
    )

    subshells = build_subshells(orbitals)

    shells = build_shells(
        orbitals, subshells
    )

    covalent, vdw = chemical_radii(z, charge)

    return {
        "species_id": species_id,
        "name": name,
        "symbol": species_symbol(
            element.symbol, a, charge
        ),
        "element_symbol": element.symbol,
        "protons": z,
        "neutrons": a - z,
        "electrons": z - charge,
        "nuclear_radius": nuclear_radius(z, a),
        "atomic_radii": combined_radial_properties(
            orbitals
        ),
        "covalent_radius": covalent,
        "vdw_radius": vdw,
        "shells": shells,
        "subshells": subshells,
        "orbitals": orbitals,
        "nuclear_geometry_id": geometry.nuclear_markers(
            z, a - z
        ),
        "density_geometry_id": geometry.total_density(
            orbitals
        ),
        "fields_geometry_id": geometry.atomic_fields(
            z, orbitals
        )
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

        result.append(
            build_species(
                index,
                definition,
                geometry
            )
        )

    return result