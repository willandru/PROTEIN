import csv
import json
import math
from pathlib import Path

import numpy as np


SPECIES_COLUMNS = (
    "species_id",
    "name",
    "symbol",
    "protons",
    "neutrons",
    "electrons",
    "nuclear_radius",
    "atomic_radius",
    "covalent_radius",
    "vdw_radius",
    "shells",
    "subshells",
    "orbitals",
    "nuclear_geometry_id",
    "density_geometry_id"
)


GEOMETRY_COLUMNS = (
    "geometry_id",
    "name",
    "type",
    "primitive",
    "parameters",
    "vertices",
    "normals",
    "indices",
    "phase"
)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def validate_finite(value, path="root"):
    if isinstance(value, dict):
        for key, item in value.items():
            validate_finite(
                item,
                f"{path}.{key}"
            )

    elif isinstance(value, (list, tuple)):
        for index, item in enumerate(value):
            validate_finite(
                item,
                f"{path}[{index}]"
            )

    elif isinstance(value, float):
        require(
            math.isfinite(value),
            f"Nonfinite value: {path}"
        )


def validate_radius(radius, nullable=True):
    if radius is None:
        require(
            nullable,
            "Missing required radius"
        )

        return

    require(
        isinstance(radius, (int, float)),
        "Invalid radius type"
    )

    require(
        math.isfinite(radius) and radius > 0,
        "Invalid radius value"
    )


def validate_radii(radii):
    for key in (
        "mean",
        "rms",
        "r90",
        "r95",
        "r99"
    ):
        validate_radius(
            radii[key],
            nullable=False
        )

    require(
        radii["r90"]
        <= radii["r95"]
        <= radii["r99"],
        "Invalid probability radii order"
    )


def validate_geometry(resource, geometry_map):
    geometry_id = resource["geometry_id"]

    vertices = resource["vertices"]
    normals = resource["normals"]
    indices = resource["indices"]
    phase = resource["phase"]

    primitive = resource["primitive"]
    parameters = resource["parameters"]

    validate_finite(resource)

    if vertices:
        array = np.asarray(
            vertices,
            dtype=np.float64
        )

        require(
            array.ndim == 2 and array.shape[1] == 3,
            f"Invalid vertices: {geometry_id}"
        )

    if normals:
        array = np.asarray(
            normals,
            dtype=np.float64
        )

        require(
            array.shape == (len(vertices), 3),
            f"Invalid normals: {geometry_id}"
        )

        lengths = np.linalg.norm(
            array,
            axis=1
        )

        require(
            np.all(
                np.abs(lengths - 1.0) < 1e-4
            ),
            f"Nonnormalized normals: {geometry_id}"
        )

    if indices:
        array = np.asarray(indices)

        require(
            array.ndim == 2 and array.shape[1] == 3,
            f"Invalid indices: {geometry_id}"
        )

        require(
            np.issubdtype(
                array.dtype,
                np.integer
            ),
            f"Noninteger indices: {geometry_id}"
        )

        require(
            int(array.min()) >= 0,
            f"Negative index: {geometry_id}"
        )

        require(
            int(array.max()) < len(vertices),
            f"Index out of range: {geometry_id}"
        )

    if phase:
        require(
            len(phase) == len(vertices),
            f"Invalid phase count: {geometry_id}"
        )

        require(
            all(value in (-1, 0, 1) for value in phase),
            f"Invalid phase: {geometry_id}"
        )

    if primitive == "triangles":
        require(
            bool(vertices and normals and indices),
            f"Incomplete mesh: {geometry_id}"
        )

    elif primitive == "points":
        require(
            bool(vertices),
            f"Empty point cloud: {geometry_id}"
        )

        require(
            not normals and not indices,
            f"Redundant cloud data: {geometry_id}"
        )

    elif primitive == "analytic_sphere":
        require(
            not vertices and not normals and not indices,
            f"Redundant sphere data: {geometry_id}"
        )

        validate_radius(
            parameters["radius"],
            nullable=False
        )

    elif primitive == "analytic_spheres":
        require(
            not vertices and not normals and not indices,
            f"Redundant analytic surfaces: {geometry_id}"
        )

        require(
            bool(parameters["surfaces"]),
            f"Empty analytic surfaces: {geometry_id}"
        )

        for surface in parameters["surfaces"]:
            validate_radius(
                surface["radius"],
                nullable=False
            )

    elif primitive == "sphere_instances":
        require(
            bool(vertices),
            f"Missing sphere instances: {geometry_id}"
        )

        require(
            not normals and not indices,
            f"Redundant instance data: {geometry_id}"
        )

    elif primitive == "geometry_reference":
        require(
            not vertices and not normals and not indices,
            f"Redundant referenced geometry: {geometry_id}"
        )

        validate_radius(
            parameters["scale"],
            nullable=False
        )

    else:
        raise ValueError(
            f"Unsupported primitive: {primitive}"
        )

    for field in (
        "sphere_id",
        "geometry_id"
    ):
        if field in parameters:
            reference = parameters[field]

            require(
                reference in geometry_map,
                f"Invalid reference: {geometry_id}"
            )

            require(
                reference < geometry_id,
                f"Forward or cyclic reference: {geometry_id}"
            )

    if "sphere_id" in parameters:
        sphere = geometry_map[
            parameters["sphere_id"]
        ]

        require(
            sphere["primitive"] == "analytic_sphere",
            "Invalid sphere reference"
        )


def validate_rotation(rotation):
    matrix = np.asarray(
        rotation,
        dtype=np.float64
    )

    require(
        matrix.shape == (3, 3),
        "Invalid rotation dimensions"
    )

    require(
        np.allclose(
            matrix.T @ matrix,
            np.eye(3),
            atol=1e-7
        ),
        "Nonorthogonal rotation"
    )

    require(
        abs(
            np.linalg.det(matrix) - 1.0
        ) < 1e-7,
        "Invalid rotation determinant"
    )


def validate_reference(
    geometry_map,
    geometry_id,
    expected_type
):
    require(
        geometry_id in geometry_map,
        f"Missing geometry: {geometry_id}"
    )

    resource = geometry_map[geometry_id]

    require(
        resource["type"] == expected_type,
        f"Unexpected geometry type: {geometry_id}"
    )

    return resource


def validate_species(species, geometry_map):
    validate_finite(species)

    for field in (
        "protons",
        "neutrons",
        "electrons"
    ):
        value = species[field]

        require(
            isinstance(value, int) and value >= 0,
            f"Invalid particle count: {field}"
        )

    require(
        species["protons"] > 0,
        "Species without protons"
    )

    validate_radius(
        species["nuclear_radius"],
        nullable=False
    )

    for field in (
        "atomic_radius",
        "covalent_radius",
        "vdw_radius"
    ):
        validate_radius(
            species[field]
        )

    orbitals = species["orbitals"]
    subshells = species["subshells"]
    shells = species["shells"]

    total = sum(
        orbital["electrons"]
        for orbital in orbitals
    )

    require(
        total == species["electrons"],
        "Electron count mismatch"
    )

    orbital_keys = set()

    for orbital in orbitals:
        n = orbital["n"]
        l = orbital["l"]
        index = orbital["index"]

        key = (n, l, index)

        require(
            key not in orbital_keys,
            "Duplicate orbital"
        )

        orbital_keys.add(key)

        require(
            0 <= l < n,
            "Invalid quantum numbers"
        )

        require(
            0 <= index < 2 * l + 1,
            "Invalid orbital index"
        )

        require(
            orbital["electrons"] in (0, 1, 2),
            "Invalid orbital occupation"
        )

        validate_radius(
            orbital["scale"],
            nullable=False
        )

        validate_rotation(
            orbital["rotation"]
        )

        validate_radii(
            orbital["radii"]
        )

        validate_reference(
            geometry_map,
            orbital["surface_id"],
            "orbital_surface"
        )

        validate_reference(
            geometry_map,
            orbital["cloud_id"],
            "orbital_cloud"
        )

        markers = validate_reference(
            geometry_map,
            orbital["markers_id"],
            "orbital_markers"
        )

        require(
            len(markers["vertices"]) == 2,
            "Invalid orbital marker capacity"
        )

    orbital_membership = []

    for subshell in subshells:
        indices = subshell["orbital_indices"]

        require(
            len(indices) == 2 * subshell["l"] + 1,
            "Invalid subshell degeneracy"
        )

        for index in indices:
            require(
                0 <= index < len(orbitals),
                "Invalid orbital reference"
            )

            orbital = orbitals[index]

            require(
                orbital["n"] == subshell["n"]
                and orbital["l"] == subshell["l"],
                "Incorrect subshell membership"
            )

        occupation = sum(
            orbitals[index]["electrons"]
            for index in indices
        )

        require(
            occupation == subshell["electrons"],
            "Subshell occupation mismatch"
        )

        orbital_membership.extend(indices)

        validate_radii(
            subshell["radii"]
        )

    require(
        sorted(orbital_membership)
        == list(range(len(orbitals))),
        "Invalid orbital membership"
    )

    subshell_membership = []

    for shell in shells:
        indices = shell["subshell_indices"]

        for index in indices:
            require(
                0 <= index < len(subshells),
                "Invalid subshell reference"
            )

            require(
                subshells[index]["n"] == shell["n"],
                "Incorrect shell membership"
            )

        occupation = sum(
            subshells[index]["electrons"]
            for index in indices
        )

        require(
            occupation == shell["electrons"],
            "Shell occupation mismatch"
        )

        subshell_membership.extend(indices)

        validate_radii(
            shell["radii"]
        )

    require(
        sorted(subshell_membership)
        == list(range(len(subshells))),
        "Invalid subshell membership"
    )

    nuclear = validate_reference(
        geometry_map,
        species["nuclear_geometry_id"],
        "nuclear_markers"
    )

    particle_types = nuclear[
        "parameters"
    ]["particle_types"]

    require(
        len(particle_types)
        == len(nuclear["vertices"]),
        "Invalid nuclear marker count"
    )

    require(
        particle_types.count("proton")
        == species["protons"],
        "Proton count mismatch"
    )

    require(
        particle_types.count("neutron")
        == species["neutrons"],
        "Neutron count mismatch"
    )

    if species["electrons"] > 0:
        validate_reference(
            geometry_map,
            species["density_geometry_id"],
            "total_density"
        )

        validate_radius(
            species["atomic_radius"],
            nullable=False
        )

    else:
        require(
            species["density_geometry_id"] is None,
            "Density assigned to electronless species"
        )

        require(
            species["atomic_radius"] is None,
            "Electronic radius assigned without electrons"
        )


def validate_catalog(species, resources):
    require(
        len(species) == 70,
        "Unexpected species count"
    )

    species_ids = [
        row["species_id"]
        for row in species
    ]

    require(
        len(set(species_ids)) == len(species_ids),
        "Duplicate species identifiers"
    )

    geometry_map = {
        resource["geometry_id"]: resource
        for resource in resources
    }

    require(
        len(geometry_map) == len(resources),
        "Duplicate geometry identifiers"
    )

    for resource in resources:
        require(
            set(resource) == set(GEOMETRY_COLUMNS),
            "Invalid geometry schema"
        )

        validate_geometry(
            resource,
            geometry_map
        )

    for row in species:
        require(
            set(row) == set(SPECIES_COLUMNS),
            "Invalid species schema"
        )

        validate_species(
            row,
            geometry_map
        )


def encode_value(value):
    if value is None:
        return ""

    if isinstance(value, (dict, list, tuple)):
        return json.dumps(
            value,
            ensure_ascii=False,
            separators=(",", ":"),
            allow_nan=False
        )

    if isinstance(value, float):
        return format(
            value,
            ".12g"
        )

    return value


def write_csv(path, rows, columns):
    path = Path(path)

    temporary = path.with_suffix(
        path.suffix + ".tmp"
    )

    with temporary.open(
        "w",
        encoding="utf-8",
        newline=""
    ) as stream:
        writer = csv.DictWriter(
            stream,
            fieldnames=columns
        )

        writer.writeheader()

        for row in rows:
            writer.writerow({
                column: encode_value(row[column])
                for column in columns
            })

    temporary.replace(path)


def export_catalog(directory, species, resources):
    directory = Path(directory)

    directory.mkdir(
        parents=True,
        exist_ok=True
    )

    validate_catalog(
        species,
        resources
    )

    species_path = directory / "atomic_species.csv"

    geometry_path = directory / "atomic_geometry.csv"

    write_csv(
        species_path,
        species,
        SPECIES_COLUMNS
    )

    write_csv(
        geometry_path,
        resources,
        GEOMETRY_COLUMNS
    )

    return species_path, geometry_path