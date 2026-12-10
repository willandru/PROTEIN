import csv
import hashlib
import json
import math

from pathlib import Path

import numpy as np

import atomic_model as model


OUTPUT_DIR = Path(__file__).resolve().parent / "data"

SPECIES_PATH = OUTPUT_DIR / "atomic_species.csv"
GEOMETRY_PATH = OUTPUT_DIR / "atomic_geometry.csv"

ELECTRON_MASS_U = 0.000548579909065
U_ENERGY_EV = 931494102.42

EXPECTED_SPECIES = 70
EXPECTED_ELEMENTS = 30


SPECIES_COLUMNS = [
    "species_id",
    "name",
    "common_name",
    "symbol",
    "atomic_number",
    "mass_number",
    "charge",
    "protons",
    "neutrons",
    "electrons",
    "neutral_isotope_mass",
    "atomic_mass",
    "nuclear_state",
    "nuclear_spin",
    "nuclear_stability",
    "nuclear_radius",
    "electron_configuration",
    "electronic_state",
    "electronic_spin",
    "shell_count",
    "subshell_count",
    "orbital_count",
    "unpaired_electrons",
    "electronic_mean_radius",
    "electronic_rms_radius",
    "electronic_radius_90",
    "electronic_radius_95",
    "electronic_radius_99",
    "covalent_radius",
    "vdw_radius",
    "ionization_energy",
    "electron_affinity",
    "electronegativity",
    "polarizability",
    "shell_data",
    "subshell_data",
    "orbital_data",
    "nuclear_method",
    "electronic_method",
]


GEOMETRY_COLUMNS = [
    "geometry_id",
    "geometry_type",
    "species_ids",
    "n",
    "l",
    "orbital_index",
    "primitive_type",
    "coordinate_unit",
    "vertex_count",
    "index_count",
    "vertices",
    "normals",
    "indices",
    "phase",
    "attributes",
    "references",
    "containment",
    "geometry_method",
]


JSON_SPECIES_COLUMNS = {
    "shell_data",
    "subshell_data",
    "orbital_data",
}


JSON_GEOMETRY_COLUMNS = {
    "species_ids",
    "vertices",
    "normals",
    "indices",
    "phase",
    "attributes",
    "references",
}


GRAPHICAL_FIELDS = {
    "spheres",
    "surface",
    "electron_markers",
    "vacancy_markers",
    "probability_points",
    "cloud_containment",
    "shared_meshes",
}


def serialize(value):
    return json.dumps(
        value,
        ensure_ascii=False,
        separators=(",", ":"),
        allow_nan=False,
        sort_keys=True,
    )


def optional_number(value):
    if value is None:
        return None

    value = float(value)

    if not math.isfinite(value):
        return None

    return value


def calculate_atomic_mass(species):
    Z = species["atomic_number"]
    charge = species["charge"]

    neutral_mass = species["neutral_isotope_mass"]

    if charge == 0:
        return neutral_mass

    chemical_element = model.get_element(Z)

    mass = neutral_mass - charge * ELECTRON_MASS_U

    if charge > 0:
        energies = [
            optional_number(
                chemical_element.ionenergies.get(index)
            )
            for index in range(1, charge + 1)
        ]

        if any(energy is None for energy in energies):
            return None

        mass += sum(energies) / U_ENERGY_EV

    elif charge == -1:
        affinity = optional_number(
            chemical_element.electron_affinity
        )

        if affinity is None:
            return None

        mass -= affinity / U_ENERGY_EV

    else:
        return None

    return round(mass, 12)


def calculate_electronic_rms_radius(species):
    electrons = species["electrons"]

    if electrons == 0:
        return None

    squared_radius = sum(
        subshell["electrons"]
        * subshell["rms_radius"] ** 2
        for subshell in species["subshell_geometry"]
    )

    return round(
        math.sqrt(squared_radius / electrons),
        10,
    )


def get_electronegativity(species):
    if species["charge"] != 0:
        return None

    chemical_element = model.get_element(
        species["atomic_number"]
    )

    return optional_number(
        chemical_element.en_pauling
    )


def get_polarizability(species):
    if species["charge"] != 0:
        return None

    chemical_element = model.get_element(
        species["atomic_number"]
    )

    polarizability = optional_number(
        chemical_element.dipole_polarizability
    )

    if polarizability is None:
        return None

    return round(
        polarizability * model.BOHR_RADIUS ** 3,
        10,
    )


def extract_physical_fields(data):
    return {
        key: value
        for key, value in data.items()
        if key not in GRAPHICAL_FIELDS
    }


def create_shell_data(species):
    shells = []

    for shell in species["shell_geometry"]:
        data = extract_physical_fields(shell)

        n = shell["n"]

        represented_capacity = sum(
            2 * (2 * subshell["l"] + 1)
            for subshell in species["subshell_geometry"]
            if subshell["n"] == n
        )

        data["capacity"] = 2 * n ** 2

        data["vacancies"] = (
            data["capacity"] - data["electrons"]
        )

        data["represented_capacity"] = (
            represented_capacity
        )

        data["represented_vacancies"] = (
            represented_capacity - data["electrons"]
        )

        shells.append(data)

    return shells


def create_subshell_data(species):
    subshells = []

    for subshell in species["subshell_geometry"]:
        data = extract_physical_fields(subshell)

        l = subshell["l"]

        data["capacity"] = 2 * (2 * l + 1)

        data["vacancies"] = (
            data["capacity"] - data["electrons"]
        )

        subshells.append(data)

    return subshells


def create_orbital_data(species):
    orbitals = []

    for orbital in species["orbital_geometry"]:
        data = extract_physical_fields(orbital)

        data["capacity"] = 2

        data["vacancies"] = (
            2 - data["electrons"]
        )

        orbitals.append(data)

    return orbitals


def create_species_row(species):
    row = {
        column: species.get(column)
        for column in SPECIES_COLUMNS
    }

    row["atomic_mass"] = calculate_atomic_mass(
        species
    )

    row["electronic_rms_radius"] = (
        calculate_electronic_rms_radius(species)
    )

    row["electronegativity"] = (
        get_electronegativity(species)
    )

    row["polarizability"] = (
        get_polarizability(species)
    )

    row["shell_data"] = create_shell_data(
        species
    )

    row["subshell_data"] = create_subshell_data(
        species
    )

    row["orbital_data"] = create_orbital_data(
        species
    )

    return row


class GeometryRegistry:

    def __init__(self):
        self.rows = []
        self.signatures = {}

    def register(
        self,
        species_id,
        geometry_type,
        primitive_type,
        vertices=None,
        normals=None,
        indices=None,
        phase=None,
        attributes=None,
        reference=None,
        n=None,
        l=None,
        orbital_index=None,
        containment=None,
        coordinate_unit="angstrom",
        geometry_method=None,
    ):
        vertices = (
            [] if vertices is None else vertices
        )

        normals = (
            [] if normals is None else normals
        )

        indices = (
            [] if indices is None else indices
        )

        phase = (
            [] if phase is None else phase
        )

        attributes = (
            {} if attributes is None else attributes
        )

        signature_data = {
            "geometry_type": geometry_type,
            "primitive_type": primitive_type,
            "coordinate_unit": coordinate_unit,
            "vertices": vertices,
            "normals": normals,
            "indices": indices,
            "phase": phase,
            "attributes": attributes,
            "n": n,
            "l": l,
            "orbital_index": orbital_index,
            "containment": containment,
            "geometry_method": geometry_method,
        }

        signature = hashlib.sha256(
            serialize(signature_data).encode("utf-8")
        ).hexdigest()

        if signature in self.signatures:
            geometry_id = self.signatures[signature]

            row = self.rows[geometry_id - 1]

            if species_id not in row["species_ids"]:
                row["species_ids"].append(species_id)

            if reference is not None:
                if reference not in row["references"]:
                    row["references"].append(reference)

            return geometry_id

        geometry_id = len(self.rows) + 1

        row = {
            "geometry_id": geometry_id,
            "geometry_type": geometry_type,
            "species_ids": [species_id],
            "n": n,
            "l": l,
            "orbital_index": orbital_index,
            "primitive_type": primitive_type,
            "coordinate_unit": coordinate_unit,
            "vertex_count": len(vertices),
            "index_count": (
                sum(len(face) for face in indices)
                if indices
                else 0
            ),
            "vertices": vertices,
            "normals": normals,
            "indices": indices,
            "phase": phase,
            "attributes": attributes,
            "references": (
                [reference]
                if reference is not None
                else []
            ),
            "containment": containment,
            "geometry_method": geometry_method,
        }

        self.rows.append(row)

        self.signatures[signature] = geometry_id

        return geometry_id

    def register_mesh(
        self,
        species_id,
        geometry_type,
        mesh,
        reference,
        n=None,
        l=None,
        orbital_index=None,
        coordinate_unit="angstrom",
        geometry_method=None,
    ):
        if mesh is None:
            return None

        attributes = {
            key: value
            for key, value in mesh.items()
            if key not in {
                "vertices",
                "normals",
                "indices",
                "phase",
            }
        }

        return self.register(
            species_id=species_id,
            geometry_type=geometry_type,
            primitive_type="triangles",
            vertices=mesh["vertices"],
            normals=mesh.get("normals", []),
            indices=mesh["indices"],
            phase=mesh.get("phase", []),
            attributes=attributes,
            reference=reference,
            n=n,
            l=l,
            orbital_index=orbital_index,
            containment=mesh.get(
                "target_probability"
            ),
            coordinate_unit=coordinate_unit,
            geometry_method=geometry_method,
        )

    def register_points(
        self,
        species_id,
        geometry_type,
        points,
        reference,
        attributes=None,
        n=None,
        l=None,
        orbital_index=None,
        containment=None,
        geometry_method=None,
    ):
        if not points:
            return None

        return self.register(
            species_id=species_id,
            geometry_type=geometry_type,
            primitive_type="points",
            vertices=points,
            attributes=attributes,
            reference=reference,
            n=n,
            l=l,
            orbital_index=orbital_index,
            containment=containment,
            geometry_method=geometry_method,
        )

    def validate(self, valid_species_ids):
        for expected_id, row in enumerate(
            self.rows,
            start=1,
        ):
            geometry_id = row["geometry_id"]

            if geometry_id != expected_id:
                raise ValueError(
                    "Identificador geométrico inválido."
                )

            if not set(row["species_ids"]).issubset(
                valid_species_ids
            ):
                raise ValueError(
                    f"Especie inválida: {geometry_id}"
                )

            vertices = np.asarray(
                row["vertices"],
                dtype=np.float64,
            )

            if vertices.ndim != 2:
                raise ValueError(
                    f"Vértices inválidos: {geometry_id}"
                )

            if vertices.shape[1] != 3:
                raise ValueError(
                    f"Dimensión inválida: {geometry_id}"
                )

            if not np.all(np.isfinite(vertices)):
                raise ValueError(
                    f"Coordenadas no finitas: {geometry_id}"
                )

            if len(vertices) != row["vertex_count"]:
                raise ValueError(
                    f"Conteo incorrecto: {geometry_id}"
                )

            if row["primitive_type"] == "triangles":
                self.validate_triangles(row)

            elif row["primitive_type"] == "points":
                if row["indices"]:
                    raise ValueError(
                        f"Índices inesperados: {geometry_id}"
                    )

            else:
                raise ValueError(
                    f"Primitiva inválida: {geometry_id}"
                )

            for reference in row["references"]:
                if reference["species_id"] not in (
                    row["species_ids"]
                ):
                    raise ValueError(
                        f"Referencia inválida: {geometry_id}"
                    )

    @staticmethod
    def validate_triangles(row):
        geometry_id = row["geometry_id"]

        vertices = row["vertices"]

        indices = np.asarray(
            row["indices"],
            dtype=np.int64,
        )

        if indices.ndim != 2:
            raise ValueError(
                f"Índices inválidos: {geometry_id}"
            )

        if indices.shape[1] != 3:
            raise ValueError(
                f"Triángulos inválidos: {geometry_id}"
            )

        if indices.min() < 0:
            raise ValueError(
                f"Índice negativo: {geometry_id}"
            )

        if indices.max() >= len(vertices):
            raise ValueError(
                f"Índice fuera de rango: {geometry_id}"
            )

        if indices.size != row["index_count"]:
            raise ValueError(
                f"Conteo de índices inválido: {geometry_id}"
            )

        normals = np.asarray(
            row["normals"],
            dtype=np.float64,
        )

        if normals.shape != (len(vertices), 3):
            raise ValueError(
                f"Normales inválidas: {geometry_id}"
            )

        if not np.all(np.isfinite(normals)):
            raise ValueError(
                f"Normales no finitas: {geometry_id}"
            )

        phase = row["phase"]

        if phase:
            if len(phase) != len(vertices):
                raise ValueError(
                    f"Fase inválida: {geometry_id}"
                )

            if not set(phase).issubset({-1, 1}):
                raise ValueError(
                    f"Valores de fase inválidos: {geometry_id}"
                )


def make_reference(
    species_id,
    representation,
    scale=1.0,
    n=None,
    l=None,
    orbital_index=None,
    radius_type=None,
):
    return {
        "species_id": species_id,
        "representation": representation,
        "scale": scale,
        "n": n,
        "l": l,
        "orbital_index": orbital_index,
        "radius_type": radius_type,
    }


def register_spheres(
    registry,
    species_id,
    unit_sphere,
    spheres,
    representation,
    n=None,
    l=None,
):
    for radius_type, sphere in spheres.items():
        if sphere is None:
            continue

        registry.register_mesh(
            species_id=species_id,
            geometry_type="unit_sphere",
            mesh=unit_sphere,
            reference=make_reference(
                species_id=species_id,
                representation=representation,
                scale=sphere["radius"],
                n=n,
                l=l,
                radius_type=radius_type,
            ),
            coordinate_unit="dimensionless",
            geometry_method="shared_unit_sphere",
        )


def register_nuclear_geometry(
    registry,
    species,
    unit_sphere,
):
    species_id = species["species_id"]

    nuclear = species["nuclear_geometry"]

    registry.register_mesh(
        species_id=species_id,
        geometry_type="unit_sphere",
        mesh=unit_sphere,
        reference=make_reference(
            species_id=species_id,
            representation="nuclear_surface",
            scale=nuclear["surface"]["radius"],
        ),
        coordinate_unit="dimensionless",
        geometry_method="shared_unit_sphere",
    )

    nucleons = nuclear["nucleons"]

    registry.register_points(
        species_id=species_id,
        geometry_type="nucleons",
        points=[
            nucleon["position"]
            for nucleon in nucleons
        ],
        attributes={
            "particle_types": [
                nucleon["type"]
                for nucleon in nucleons
            ],
            "particle_ids": [
                nucleon["particle_id"]
                for nucleon in nucleons
            ],
        },
        reference=make_reference(
            species_id=species_id,
            representation="nucleus",
        ),
        geometry_method=nuclear["position_model"],
    )


def generate_occupancy_slots(
    capacity,
    occupation,
    radius,
):
    if capacity < 0:
        raise ValueError("Capacidad negativa.")

    if not 0 <= occupation <= capacity:
        raise ValueError("Ocupación inválida.")

    if capacity == 0:
        return [], []

    directions = model.fibonacci_directions(
        capacity
    )

    positions = directions * radius

    occupied = model.array_to_list(
        positions[:occupation]
    )

    vacant = model.array_to_list(
        positions[occupation:]
    )

    return occupied, vacant


def register_occupancy_markers(
    registry,
    species_id,
    occupied,
    vacant,
    representation,
    n=None,
    l=None,
    orbital_index=None,
):
    reference = make_reference(
        species_id=species_id,
        representation=representation,
        n=n,
        l=l,
        orbital_index=orbital_index,
    )

    registry.register_points(
        species_id=species_id,
        geometry_type="electron_markers",
        points=occupied,
        reference=reference,
        n=n,
        l=l,
        orbital_index=orbital_index,
        geometry_method="schematic_occupancy",
    )

    registry.register_points(
        species_id=species_id,
        geometry_type="vacancy_markers",
        points=vacant,
        reference=reference,
        n=n,
        l=l,
        orbital_index=orbital_index,
        geometry_method="schematic_occupancy",
    )


def register_shell_geometry(
    registry,
    species,
    unit_sphere,
):
    species_id = species["species_id"]

    for shell in species["shell_geometry"]:
        n = shell["n"]

        register_spheres(
            registry=registry,
            species_id=species_id,
            unit_sphere=unit_sphere,
            spheres=shell["spheres"],
            representation="shell",
            n=n,
        )

        capacity = sum(
            2 * (2 * subshell["l"] + 1)
            for subshell in species["subshell_geometry"]
            if subshell["n"] == n
        )

        occupied, vacant = generate_occupancy_slots(
            capacity=capacity,
            occupation=shell["electrons"],
            radius=shell["mean_radius"],
        )

        register_occupancy_markers(
            registry=registry,
            species_id=species_id,
            occupied=occupied,
            vacant=vacant,
            representation="shell",
            n=n,
        )


def register_subshell_geometry(
    registry,
    species,
    unit_sphere,
):
    species_id = species["species_id"]

    for subshell in species["subshell_geometry"]:
        n = subshell["n"]
        l = subshell["l"]

        register_spheres(
            registry=registry,
            species_id=species_id,
            unit_sphere=unit_sphere,
            spheres=subshell["spheres"],
            representation="subshell",
            n=n,
            l=l,
        )

        occupied, vacant = generate_occupancy_slots(
            capacity=2 * (2 * l + 1),
            occupation=subshell["electrons"],
            radius=subshell["mean_radius"],
        )

        register_occupancy_markers(
            registry=registry,
            species_id=species_id,
            occupied=occupied,
            vacant=vacant,
            representation="subshell",
            n=n,
            l=l,
        )


def generate_orbital_slots(orbital):
    points = np.asarray(
        orbital["probability_points"],
        dtype=np.float64,
    )

    if len(points) == 0:
        raise ValueError(
            "Orbital sin puntos probabilísticos."
        )

    distances = np.linalg.norm(
        points,
        axis=1,
    )

    index = int(
        np.argmin(
            np.abs(
                distances - orbital["mean_radius"]
            )
        )
    )

    first = points[index]
    second = -first

    slots = model.array_to_list(
        [first, second]
    )

    occupation = orbital["electrons"]

    if occupation not in (0, 1, 2):
        raise ValueError(
            "Ocupación orbital inválida."
        )

    return (
        slots[:occupation],
        slots[occupation:],
    )


def register_orbital_geometry(
    registry,
    species,
):
    species_id = species["species_id"]

    for orbital in species["orbital_geometry"]:
        n = orbital["n"]
        l = orbital["l"]

        orbital_index = orbital["orbital_index"]

        registry.register_mesh(
            species_id=species_id,
            geometry_type="orbital_surface",
            mesh=orbital["surface"],
            reference=make_reference(
                species_id=species_id,
                representation="orbital",
                n=n,
                l=l,
                orbital_index=orbital_index,
            ),
            n=n,
            l=l,
            orbital_index=orbital_index,
            geometry_method=model.ELECTRONIC_METHOD,
        )

        registry.register_points(
            species_id=species_id,
            geometry_type="probability_cloud",
            points=orbital["probability_points"],
            reference=make_reference(
                species_id=species_id,
                representation="probability_cloud",
                n=n,
                l=l,
                orbital_index=orbital_index,
            ),
            n=n,
            l=l,
            orbital_index=orbital_index,
            containment=orbital["cloud_containment"],
            geometry_method="orbital_probability_sampling",
        )

        occupied, vacant = generate_orbital_slots(
            orbital
        )

        register_occupancy_markers(
            registry=registry,
            species_id=species_id,
            occupied=occupied,
            vacant=vacant,
            representation="orbital",
            n=n,
            l=l,
            orbital_index=orbital_index,
        )


def register_electronic_geometry(
    registry,
    species,
    unit_sphere,
):
    species_id = species["species_id"]

    electronic = species["electronic_geometry"]

    register_spheres(
        registry=registry,
        species_id=species_id,
        unit_sphere=unit_sphere,
        spheres=electronic["spheres"],
        representation="atomic_sphere",
    )

    registry.register_mesh(
        species_id=species_id,
        geometry_type="total_density_surface",
        mesh=electronic["surface"],
        reference=make_reference(
            species_id=species_id,
            representation="total_density",
        ),
        geometry_method=model.ELECTRONIC_METHOD,
    )


def register_species_geometry(
    registry,
    species,
):
    unit_sphere = species[
        "electronic_geometry"
    ]["shared_meshes"]["unit_sphere"]

    register_nuclear_geometry(
        registry,
        species,
        unit_sphere,
    )

    register_shell_geometry(
        registry,
        species,
        unit_sphere,
    )

    register_subshell_geometry(
        registry,
        species,
        unit_sphere,
    )

    register_orbital_geometry(
        registry,
        species,
    )

    register_electronic_geometry(
        registry,
        species,
        unit_sphere,
    )


def validate_species_row(row):
    if set(row) != set(SPECIES_COLUMNS):
        raise ValueError(
            "Esquema científico inválido."
        )

    Z = row["atomic_number"]
    A = row["mass_number"]
    charge = row["charge"]

    electrons = row["electrons"]

    if row["protons"] != Z:
        raise ValueError(
            "Número de protones incorrecto."
        )

    if row["neutrons"] != A - Z:
        raise ValueError(
            "Número de neutrones incorrecto."
        )

    if electrons != Z - charge:
        raise ValueError(
            "Número de electrones incorrecto."
        )

    for column in (
        "shell_data",
        "subshell_data",
        "orbital_data",
    ):
        occupation = sum(
            entry["electrons"]
            for entry in row[column]
        )

        if occupation != electrons:
            raise ValueError(
                f"Ocupación inconsistente: {column}"
            )

        for entry in row[column]:
            capacity = entry["capacity"]
            occupied = entry["electrons"]
            vacancies = entry["vacancies"]

            if occupied + vacancies != capacity:
                raise ValueError(
                    f"Capacidad inconsistente: {column}"
                )

            if min(occupied, vacancies) < 0:
                raise ValueError(
                    f"Ocupación negativa: {column}"
                )

    for key, value in row.items():
        if isinstance(value, float):
            if not math.isfinite(value):
                raise ValueError(
                    f"Valor no finito: {key}"
                )


def validate_catalog(species_rows, registry):
    if len(species_rows) != EXPECTED_SPECIES:
        raise ValueError(
            "Cantidad de especies incorrecta."
        )

    elements = {
        row["atomic_number"]
        for row in species_rows
    }

    if len(elements) != EXPECTED_ELEMENTS:
        raise ValueError(
            "Cantidad de elementos incorrecta."
        )

    species_ids = {
        row["species_id"]
        for row in species_rows
    }

    if len(species_ids) != len(species_rows):
        raise ValueError(
            "Identificadores de especie duplicados."
        )

    for row in species_rows:
        validate_species_row(row)

    registry.validate(species_ids)


def write_csv(
    path,
    columns,
    rows,
    json_columns,
):
    with path.open(
        "w",
        encoding="utf-8-sig",
        newline="",
    ) as file:
        writer = csv.DictWriter(
            file,
            fieldnames=columns,
        )

        writer.writeheader()

        for source in rows:
            row = source.copy()

            for column in json_columns:
                row[column] = serialize(
                    row[column]
                )

            writer.writerow(row)


def export_catalog(species_rows, registry):
    OUTPUT_DIR.mkdir(
        parents=True,
        exist_ok=True,
    )

    species_temporary = SPECIES_PATH.with_suffix(
        ".csv.tmp"
    )

    geometry_temporary = GEOMETRY_PATH.with_suffix(
        ".csv.tmp"
    )

    try:
        write_csv(
            path=species_temporary,
            columns=SPECIES_COLUMNS,
            rows=species_rows,
            json_columns=JSON_SPECIES_COLUMNS,
        )

        write_csv(
            path=geometry_temporary,
            columns=GEOMETRY_COLUMNS,
            rows=registry.rows,
            json_columns=JSON_GEOMETRY_COLUMNS,
        )

        species_temporary.replace(
            SPECIES_PATH
        )

        geometry_temporary.replace(
            GEOMETRY_PATH
        )

    except Exception:
        species_temporary.unlink(
            missing_ok=True
        )

        geometry_temporary.unlink(
            missing_ok=True
        )

        raise


def generate_catalog():
    model.validate_catalog_definition()

    registry = GeometryRegistry()

    species_rows = []

    statistics = model.create_statistics()

    for species_id, specification in enumerate(
        model.SPECIES,
        start=1,
    ):
        Z, A, charge, common_name = specification

        print(
            f"[{species_id:02d}/{EXPECTED_SPECIES}] "
            f"Generando {common_name}...",
            flush=True,
        )

        species = model.generate_species(
            species_id,
            Z,
            A,
            charge,
            common_name,
        )

        model.validate_species(species)

        model.update_statistics(
            statistics,
            species,
        )

        row = create_species_row(species)

        validate_species_row(row)

        species_rows.append(row)

        register_species_geometry(
            registry,
            species,
        )

        print(
            f"    Electrones: {row['electrons']} | "
            f"Niveles: {row['shell_count']} | "
            f"Subniveles: {row['subshell_count']} | "
            f"Orbitales: {len(row['orbital_data'])}",
            flush=True,
        )

    model.validate_statistics(statistics)

    validate_catalog(
        species_rows,
        registry,
    )

    export_catalog(
        species_rows,
        registry,
    )

    return species_rows, registry, statistics


def print_summary(
    species_rows,
    registry,
    statistics,
):
    geometry_counts = {}

    for row in registry.rows:
        geometry_type = row["geometry_type"]

        geometry_counts[geometry_type] = (
            geometry_counts.get(geometry_type, 0) + 1
        )

    vertices = sum(
        row["vertex_count"]
        for row in registry.rows
    )

    triangles = sum(
        row["index_count"] // 3
        for row in registry.rows
        if row["primitive_type"] == "triangles"
    )

    references = sum(
        len(row["references"])
        for row in registry.rows
    )

    species_size = (
        SPECIES_PATH.stat().st_size / 1024 ** 2
    )

    geometry_size = (
        GEOMETRY_PATH.stat().st_size / 1024 ** 2
    )

    print()
    print("=" * 76)
    print("CATÁLOGO CIENTÍFICO")
    print("=" * 76)

    print(
        f"Especies atómicas:      "
        f"{len(species_rows)}"
    )

    print(
        f"Elementos químicos:     "
        f"{len(statistics['elements'])}"
    )

    print(
        f"Columnas científicas:   "
        f"{len(SPECIES_COLUMNS)}"
    )

    print(
        f"Electrones:             "
        f"{statistics['electrons']}"
    )

    print(
        f"Niveles electrónicos:   "
        f"{statistics['shells']}"
    )

    print(
        f"Subniveles electrónicos:"
        f" {statistics['subshells']}"
    )

    print(
        f"Orbitales espaciales:   "
        f"{statistics['orbitals']}"
    )

    print()
    print("=" * 76)
    print("CATÁLOGO GEOMÉTRICO")
    print("=" * 76)

    print(
        f"Recursos únicos:        "
        f"{len(registry.rows)}"
    )

    print(
        f"Columnas geométricas:   "
        f"{len(GEOMETRY_COLUMNS)}"
    )

    print(
        f"Referencias:            "
        f"{references}"
    )

    print(
        f"Vértices almacenados:   "
        f"{vertices}"
    )

    print(
        f"Triángulos almacenados: "
        f"{triangles}"
    )

    print()

    for geometry_type, count in sorted(
        geometry_counts.items()
    ):
        print(
            f"{geometry_type:<30} {count:>8}"
        )

    print()
    print("=" * 76)
    print("VALIDACIÓN CIENTÍFICA")
    print("=" * 76)

    print(
        f"Error volumétrico máximo: "
        f"{statistics['maximum_integral_error'] * 100:.4f} %"
    )

    print(
        f"Tolerancia volumétrica:   "
        f"{model.VOLUME_TOLERANCE * 100:.4f} %"
    )

    print()
    print("=" * 76)
    print("ARCHIVOS GENERADOS")
    print("=" * 76)

    print(
        f"atomic_species.csv:  "
        f"{species_size:.4f} MiB"
    )

    print(
        f"atomic_geometry.csv: "
        f"{geometry_size:.4f} MiB"
    )

    print(
        f"Total:               "
        f"{species_size + geometry_size:.4f} MiB"
    )

    print()
    print(f"Directorio: {OUTPUT_DIR}")

    print("=" * 76)


def main():
    print("=" * 76)
    print("PROTEIN - ATOMIC DATABASE")
    print("SCIENTIFIC AND GEOMETRIC PREPROCESSING")
    print("=" * 76)

    species_rows, registry, statistics = (
        generate_catalog()
    )

    print_summary(
        species_rows,
        registry,
        statistics,
    )


if __name__ == "__main__":
    main()