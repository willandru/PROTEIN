import math

import numpy as np

from atomic_orbitals import RADIUS_NAMES

from atomic_clouds import (
    POINTS_PER_ELECTRON,
    MAX_ORBITAL_POINTS
)

from atomic_fields import (
    ElectronicDensity,
    ElectrostaticPotential,
    real_harmonic,
    electronic_signature,
    COULOMB_CONSTANT,
    MAX_MULTIPOLE_ORDER,
    PROFILE_RELATIVE_TOLERANCE,
    PROFILE_ABSOLUTE_TOLERANCE
)

from atomic_surfaces import (
    INTEGRATION_TOLERANCE,
    MAX_GEOMETRIC_ERROR
)

from atomic_species import SPECIES


SPECIES_COLUMNS = (
    "species_id",
    "name",
    "symbol",
    "element_symbol",
    "protons",
    "neutrons",
    "electrons",
    "nuclear_radius",
    "atomic_radii",
    "covalent_radius",
    "vdw_radius",
    "shells",
    "subshells",
    "orbitals",
    "nuclear_geometry_id",
    "density_geometry_id",
    "fields_geometry_id"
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
                item, f"{path}.{key}"
            )

    elif isinstance(value, (list, tuple)):
        for index, item in enumerate(value):
            validate_finite(
                item, f"{path}[{index}]"
            )

    elif isinstance(value, float):
        require(
            math.isfinite(value),
            f"Nonfinite value: {path}"
        )


def validate_radius(value, nullable=False):
    if value is None:
        require(nullable, "Missing radius")
        return

    require(
        isinstance(value, (int, float))
        and math.isfinite(value)
        and value > 0,
        f"Invalid radius: {value}"
    )


def validate_radii(radii, occupied=True):
    require(
        set(radii) == set(RADIUS_NAMES),
        "Invalid radii schema"
    )

    if not occupied:
        require(
            all(value is None for value in radii.values()),
            "Radii assigned to empty density"
        )
        return

    for value in radii.values():
        validate_radius(value)

    require(
        radii["mean"] <= radii["rms"] + 1e-10,
        "Mean radius exceeds RMS"
    )

    require(
        radii["r90"] <= radii["r95"] <= radii["r99"],
        "Invalid probability radius order"
    )


def validate_rotation(rotation):
    matrix = np.asarray(
        rotation, dtype=np.float64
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
        abs(np.linalg.det(matrix) - 1) < 1e-7,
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


def validate_profiles(terms, extent, spherical):
    keys = set()

    for term in terms:
        l, m = term["l"], term["m"]

        require(
            isinstance(l, int)
            and isinstance(m, int)
            and 0 <= l <= MAX_MULTIPOLE_ORDER
            and l % 2 == 0
            and abs(m) <= l,
            "Invalid harmonic indices"
        )

        require(
            (l, m) not in keys,
            "Duplicate harmonic term"
        )

        keys.add((l, m))

        radius = np.asarray(term["radius"])
        values = np.asarray(term["values"])

        require(
            radius.ndim == 1
            and radius.shape == values.shape
            and len(radius) >= 2,
            "Invalid profile dimensions"
        )

        require(
            radius[0] == 0
            and np.all(np.diff(radius) > 0)
            and math.isclose(radius[-1], extent),
            "Invalid profile coordinates"
        )

        require(
            len(radius) == term["stored_samples"]
            <= term["reference_samples"],
            "Invalid profile sample count"
        )

        require(
            0 <= term["maximum_normalized_error"]
            <= 1.0 + 1e-10,
            "Profile tolerance exceeded"
        )

        require(
            term["maximum_absolute_error"] >= 0,
            "Invalid profile error"
        )

        if l > 0:
            require(
                abs(values[0]) < 1e-12,
                "Invalid anisotropic origin"
            )

    if terms:
        require(
            (0, 0) in keys,
            "Missing monopole component"
        )

    if spherical:
        require(
            keys.issubset({(0, 0)}),
            "Anisotropic spherical field"
        )


def validate_fields(parameters):
    require(
        parameters["harmonic_basis"]
        == "real_condon_shortley",
        "Invalid harmonic basis"
    )

    require(
        parameters["interpolation"] == "linear",
        "Invalid field interpolation"
    )

    require(
        parameters["nuclear_model"] == "point_charge",
        "Invalid nuclear field model"
    )

    require(
        parameters["coordinate_system"] == "angstrom"
        and parameters["density_unit"]
        == "electrons/angstrom^3"
        and parameters["potential_unit"] == "volt",
        "Invalid field units"
    )

    require(
        parameters["coulomb_constant"] == COULOMB_CONSTANT,
        "Invalid Coulomb constant"
    )

    validate_radius(parameters["extent"])

    protons = parameters["protons"]
    electrons = parameters["electrons"]

    require(
        protons > 0 and electrons >= 0,
        "Invalid field composition"
    )

    require(
        parameters["net_charge"] == protons - electrons,
        "Invalid field charge"
    )

    density = parameters["density_terms"]
    potential = parameters["electronic_potential_terms"]

    require(
        bool(density) == (electrons > 0)
        and bool(potential) == (electrons > 0),
        "Invalid electronic field presence"
    )

    for terms in (density, potential):
        validate_profiles(
            terms,
            parameters["extent"],
            parameters["spherical"]
        )


def validate_geometry(resource, geometry_map):
    require(
        set(resource) == set(GEOMETRY_COLUMNS),
        "Invalid geometry schema"
    )

    validate_finite(resource)

    primitive = resource["primitive"]
    parameters = resource["parameters"]

    vertices = resource["vertices"]
    normals = resource["normals"]
    indices = resource["indices"]
    phase = resource["phase"]

    require(
        resource["type"] != "shell_density",
        "Redundant shell geometry"
    )

    if vertices:
        require(
            np.asarray(vertices).shape == (len(vertices), 3),
            "Invalid vertices"
        )

    if normals:
        array = np.asarray(normals)

        require(
            array.shape == (len(vertices), 3)
            and np.allclose(
                np.linalg.norm(array, axis=1),
                1.0,
                atol=1e-5
            ),
            "Invalid normals"
        )

    if indices:
        array = np.asarray(indices)

        require(
            array.shape == (len(indices), 3)
            and np.issubdtype(array.dtype, np.integer)
            and array.min() >= 0
            and array.max() < len(vertices),
            "Invalid triangle indices"
        )

    if phase:
        require(
            len(phase) == len(vertices)
            and all(p in (-1, 0, 1) for p in phase),
            "Invalid orbital phase"
        )

    if primitive == "triangles":
        require(
            bool(vertices and normals and indices),
            "Incomplete triangle mesh"
        )

    elif primitive in ("points", "sphere_instances"):
        require(
            bool(vertices) and not normals and not indices,
            "Invalid point geometry"
        )

        if resource["type"] == "orbital_cloud":
            require(
                len(vertices) == MAX_ORBITAL_POINTS,
                "Invalid orbital cloud size"
            )

    elif primitive == "analytic_sphere":
        validate_radius(parameters["radius"])

    elif primitive == "analytic_spheres":
        require(
            bool(parameters["surfaces"]),
            "Missing analytic surfaces"
        )

        for surface in parameters["surfaces"]:
            validate_radius(surface["radius"])

            require(
                isinstance(surface["outward"], bool),
                "Invalid surface orientation"
            )

            if "phase" in surface:
                require(
                    surface["phase"] in (-1, 0, 1),
                    "Invalid analytic phase"
                )

    elif primitive == "geometry_reference":
        validate_radius(parameters["scale"])
        validate_rotation(parameters["rotation"])

    elif primitive == "radial_harmonics":
        require(
            resource["type"] == "atomic_fields",
            "Invalid field geometry type"
        )

        validate_fields(parameters)

    else:
        raise ValueError(
            f"Unsupported primitive: {primitive}"
        )

    if primitive in (
        "analytic_sphere",
        "analytic_spheres",
        "geometry_reference",
        "radial_harmonics"
    ):
        require(
            not any((vertices, normals, indices, phase)),
            "Redundant geometry arrays"
        )

    for field in ("sphere_id", "geometry_id"):
        if field in parameters:
            reference = parameters[field]

            require(
                reference in geometry_map
                and reference < resource["geometry_id"],
                "Invalid or cyclic geometry reference"
            )

    if "sphere_id" in parameters:
        require(
            geometry_map[
                parameters["sphere_id"]
            ]["primitive"] == "analytic_sphere",
            "Invalid sphere reference"
        )

    if "integration_error" in parameters:
        require(
            0 <= parameters["integration_error"]
            <= INTEGRATION_TOLERANCE,
            "Excessive integration error"
        )

    if "geometric_error" in parameters:
        require(
            0 <= parameters["geometric_error"]
            <= MAX_GEOMETRIC_ERROR,
            "Excessive geometric error"
        )


def validate_orbitals(orbitals, geometry_map):
    keys = set()

    for orbital in orbitals:
        n, l, index = (
            orbital["n"],
            orbital["l"],
            orbital["index"]
        )

        key = (n, l, index)

        require(
            key not in keys
            and 0 <= l < n
            and 0 <= index < 2 * l + 1,
            "Invalid or duplicate orbital"
        )

        keys.add(key)

        electrons = orbital["electrons"]

        require(
            electrons in (0, 1, 2),
            "Invalid orbital occupation"
        )

        require(
            orbital["cloud_points"]
            == electrons * POINTS_PER_ELECTRON,
            "Invalid active cloud count"
        )

        require(
            orbital["radial_nodes"] == n - l - 1
            and orbital["angular_nodes"] == l,
            "Invalid orbital nodes"
        )

        validate_radius(orbital["scale"])
        validate_rotation(orbital["rotation"])
        validate_radii(orbital["radii"])

        for field, kind in (
            ("surface_id", "orbital_surface"),
            ("cloud_id", "orbital_cloud"),
            ("markers_id", "orbital_markers")
        ):
            validate_reference(
                geometry_map,
                orbital[field],
                kind
            )

        markers = geometry_map[orbital["markers_id"]]

        require(
            len(markers["vertices"]) == 2,
            "Invalid marker capacity"
        )


def validate_subshells(subshells, orbitals):
    membership = []

    for subshell in subshells:
        indices = subshell["orbital_indices"]

        require(
            len(indices) == 2 * subshell["l"] + 1,
            "Invalid subshell degeneracy"
        )

        require(
            all(0 <= i < len(orbitals) for i in indices),
            "Invalid orbital reference"
        )

        components = [orbitals[i] for i in indices]

        require(
            all(
                o["n"] == subshell["n"]
                and o["l"] == subshell["l"]
                for o in components
            ),
            "Invalid subshell membership"
        )

        electrons = sum(
            o["electrons"] for o in components
        )

        require(
            electrons == subshell["electrons"]
            and subshell["capacity"]
            == 2 * (2 * subshell["l"] + 1),
            "Invalid subshell occupation"
        )

        validate_radii(
            subshell["radii"],
            occupied=electrons > 0
        )

        membership.extend(indices)

    require(
        sorted(membership) == list(range(len(orbitals))),
        "Invalid orbital coverage"
    )


def validate_shells(shells, subshells, orbitals):
    membership = []
    orbital_membership = []

    outermost = max(
        (
            s["n"]
            for s in shells
            if s["electrons"] > 0
        ),
        default=None
    )

    for shell in shells:
        indices = shell["subshell_indices"]

        require(
            "density_geometry_id" not in shell,
            "Redundant shell density reference"
        )

        require(
            all(0 <= i < len(subshells) for i in indices),
            "Invalid subshell reference"
        )

        components = [subshells[i] for i in indices]

        require(
            all(s["n"] == shell["n"] for s in components),
            "Invalid shell membership"
        )

        electrons = sum(
            s["electrons"] for s in components
        )

        expected = sorted(
            i
            for s in components
            for i in s["orbital_indices"]
        )

        require(
            sorted(shell["orbital_indices"]) == expected,
            "Invalid shell orbital membership"
        )

        require(
            shell["electrons"] == electrons
            and shell["capacity"] == 2 * shell["n"] ** 2,
            "Invalid shell occupation"
        )

        require(
            shell["outermost_occupied"]
            == (electrons > 0 and shell["n"] == outermost),
            "Invalid outermost shell"
        )

        validate_radii(
            shell["radii"],
            occupied=electrons > 0
        )

        membership.extend(indices)
        orbital_membership.extend(expected)

    require(
        sorted(membership) == list(range(len(subshells)))
        and sorted(orbital_membership)
        == list(range(len(orbitals))),
        "Invalid shell coverage"
    )


def reconstruct_terms(terms, radius, mu, phi):
    result = np.zeros_like(radius)

    for term in terms:
        radial = np.interp(
            radius,
            term["radius"],
            term["values"]
        )

        result += radial * real_harmonic(
            term["l"],
            term["m"],
            mu,
            phi
        )

    return result


def validate_field_reconstruction(species, parameters):
    density = ElectronicDensity(species["orbitals"])

    potential = ElectrostaticPotential(
        species["protons"], density
    )

    extent = parameters["extent"]

    minimum = (
        density.minimum_scale * 1e-6
        if density.minimum_scale is not None
        else extent * 1e-6
    )

    rng = np.random.default_rng(42)

    radius = np.geomspace(minimum, extent, 2048)
    mu = rng.uniform(-1.0, 1.0, len(radius))
    phi = rng.uniform(0.0, 2 * math.pi, len(radius))

    transverse = np.sqrt(1.0 - mu ** 2)

    x = radius * transverse * np.cos(phi)
    y = radius * transverse * np.sin(phi)
    z = radius * mu

    expected_density = density(x, y, z)

    reconstructed_density = reconstruct_terms(
        parameters["density_terms"],
        radius, mu, phi
    )

    expected_voltage = potential(x, y, z)

    electronic = reconstruct_terms(
        parameters["electronic_potential_terms"],
        radius, mu, phi
    )

    reconstructed_voltage = COULOMB_CONSTANT * (
        species["protons"] / radius - electronic
    )

    density_scale = max(
        float(expected_density.max()),
        1e-30
    )

    require(
        np.min(reconstructed_density)
        >= -1e-5 * density_scale,
        "Excessive negative reconstructed density"
    )

    require(
        np.allclose(
            reconstructed_density,
            expected_density,
            rtol=0.01,
            atol=1e-6 * density_scale
        ),
        "Electronic density reconstruction failure"
    )

    expected_electronic = (
        species["protons"] / radius
        - expected_voltage / COULOMB_CONSTANT
    )

    require(
        np.allclose(
            electronic,
            expected_electronic,
            rtol=0.01,
            atol=1e-7
        ),
        "Electronic potential reconstruction failure"
    )

    require(
        np.all(np.isfinite(reconstructed_voltage)),
        "Nonfinite reconstructed voltage"
    )


def validate_species(species, geometry_map):
    require(
        set(species) == set(SPECIES_COLUMNS),
        "Invalid species schema"
    )

    validate_finite(species)

    for field in ("protons", "neutrons", "electrons"):
        require(
            isinstance(species[field], int)
            and species[field] >= 0,
            "Invalid particle count"
        )

    require(
        species["protons"] > 0,
        "Species without protons"
    )

    validate_radius(species["nuclear_radius"])
    validate_radius(species["covalent_radius"], True)
    validate_radius(species["vdw_radius"], True)

    electrons = species["electrons"]
    orbitals = species["orbitals"]
    subshells = species["subshells"]

    validate_radii(
        species["atomic_radii"],
        occupied=electrons > 0
    )

    require(
        sum(o["electrons"] for o in orbitals) == electrons,
        "Electron count mismatch"
    )

    validate_orbitals(orbitals, geometry_map)
    validate_subshells(subshells, orbitals)
    validate_shells(species["shells"], subshells, orbitals)

    nucleus = validate_reference(
        geometry_map,
        species["nuclear_geometry_id"],
        "nuclear_markers"
    )

    particles = nucleus["parameters"]["particle_types"]

    require(
        len(particles) == len(nucleus["vertices"])
        and particles.count("proton") == species["protons"]
        and particles.count("neutron") == species["neutrons"]
        and len(particles)
        == species["protons"] + species["neutrons"],
        "Invalid nuclear composition"
    )

    if electrons > 0:
        validate_reference(
            geometry_map,
            species["density_geometry_id"],
            "total_density"
        )
    else:
        require(
            species["density_geometry_id"] is None,
            "Density assigned to electronless species"
        )

    fields = validate_reference(
        geometry_map,
        species["fields_geometry_id"],
        "atomic_fields"
    )

    parameters = fields["parameters"]

    require(
        parameters["protons"] == species["protons"]
        and parameters["electrons"] == electrons,
        "Field composition mismatch"
    )

    return parameters


def validate_catalog(species, resources):
    require(
        len(species) == len(SPECIES),
        "Unexpected species count"
    )

    require(
        [s["species_id"] for s in species]
        == list(range(1, len(species) + 1)),
        "Invalid species identifiers"
    )

    require(
        [r["geometry_id"] for r in resources]
        == list(range(1, len(resources) + 1)),
        "Invalid geometry identifiers"
    )

    geometry_map = {
        r["geometry_id"]: r
        for r in resources
    }

    identities = set()
    validated_fields = {}

    for resource in resources:
        validate_geometry(resource, geometry_map)

    for row in species:
        identity = (
            row["protons"],
            row["neutrons"],
            row["electrons"]
        )

        require(
            identity not in identities,
            "Duplicate atomic species"
        )

        identities.add(identity)

        parameters = validate_species(
            row, geometry_map
        )

        field_id = row["fields_geometry_id"]

        signature = (
            row["protons"],
            electronic_signature(row["orbitals"])
        )

        if field_id not in validated_fields:
            validate_field_reconstruction(
                row, parameters
            )

            validated_fields[field_id] = signature

        else:
            require(
                validated_fields[field_id] == signature,
                "Incompatible shared atomic field"
            )

    return True