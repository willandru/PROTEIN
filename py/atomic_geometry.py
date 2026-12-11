import math

import numpy as np
import fast_simplification

from scipy.optimize import brentq
from scipy.spatial import cKDTree
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from skimage.measure import marching_cubes

from atomic_orbitals import (
    ORBITAL_NAMES,
    radial_wavefunction,
    radial_distribution,
    probability_radius,
    angular_wavefunction,
    evaluate_wavefunction
)


SURFACE_PROBABILITY = 0.90
CLOUD_PROBABILITY = 0.99
CLOUD_POINTS = 512

GRID_RESOLUTIONS = (65, 97, 129, 161, 193)

INTEGRATION_TOLERANCE = 0.02

ORBITAL_TRIANGLES = 1200
DENSITY_TRIANGLES = 2400

MAX_GEOMETRIC_ERROR = 0.035

GEOMETRY_PRECISION = 7
RANDOM_SEED = 42


def serialize_array(values):
    array = np.asarray(values)

    if np.issubdtype(array.dtype, np.integer):
        return array.tolist()

    return np.round(
        array,
        GEOMETRY_PRECISION
    ).tolist()


def normalize_vectors(vectors):
    vectors = np.asarray(
        vectors,
        dtype=np.float64
    )

    lengths = np.linalg.norm(
        vectors,
        axis=1,
        keepdims=True
    )

    return np.divide(
        vectors,
        lengths,
        out=np.zeros_like(vectors),
        where=lengths > 1e-30
    )


def integration_axis(extent, scale, resolution):
    stretch = np.arcsinh(extent / scale)

    coordinate = np.linspace(
        -stretch,
        stretch,
        resolution
    )

    return scale * np.sinh(coordinate)


def integration_weights(axis):
    weights = np.empty_like(axis)

    weights[0] = (
        axis[1] - axis[0]
    ) / 2.0

    weights[-1] = (
        axis[-1] - axis[-2]
    ) / 2.0

    weights[1:-1] = (
        axis[2:] - axis[:-2]
    ) / 2.0

    return weights


def density_grid(
    evaluator,
    extent,
    minimum_scale,
    expected
):
    last_error = math.inf

    for resolution in GRID_RESOLUTIONS:
        axis = integration_axis(
            extent,
            minimum_scale,
            resolution
        )

        x, y, z = np.meshgrid(
            axis,
            axis,
            axis,
            indexing="ij",
            sparse=True
        )

        density = np.asarray(
            evaluator(x, y, z),
            dtype=np.float64
        )

        if not np.all(np.isfinite(density)):
            raise ValueError(
                "Nonfinite electronic density"
            )

        if np.any(density < 0.0):
            raise ValueError(
                "Negative electronic density"
            )

        weights = integration_weights(axis)

        volume = (
            weights[:, None, None]
            * weights[None, :, None]
            * weights[None, None, :]
        )

        mass = density * volume

        integrated = float(mass.sum())

        error = abs(
            integrated - expected
        ) / expected

        last_error = error

        if error <= INTEGRATION_TOLERANCE:
            return axis, density, mass, error

    raise RuntimeError(
        "Density integration failed: "
        f"relative error={last_error:.6f}"
    )


def density_threshold(
    density,
    mass,
    expected,
    probability
):
    values = np.asarray(
        density,
        dtype=np.float64
    ).ravel()

    masses = np.asarray(
        mass,
        dtype=np.float64
    ).ravel()

    if not 0.0 < probability < 1.0:
        raise ValueError(
            "Invalid containment probability"
        )

    order = np.argsort(values)[::-1]

    cumulative = np.cumsum(
        masses[order]
    )

    target = expected * probability

    index = int(
        np.searchsorted(
            cumulative,
            target
        )
    )

    if index >= len(order):
        raise ValueError(
            "Insufficient integrated probability"
        )

    threshold = float(
        values[order[index]]
    )

    if not math.isfinite(threshold) or threshold <= 0.0:
        raise ValueError(
            "Invalid density threshold"
        )

    return threshold


def radial_surface_crossings(
    radius,
    density,
    threshold,
    evaluator
):
    radius = np.asarray(
        radius,
        dtype=np.float64
    )

    density = np.asarray(
        density,
        dtype=np.float64
    )

    if radius.ndim != 1:
        raise ValueError(
            "Invalid radial coordinates"
        )

    if radius.shape != density.shape:
        raise ValueError(
            "Radial density shape mismatch"
        )

    if np.any(np.diff(radius) <= 0.0):
        raise ValueError(
            "Radial coordinates must be increasing"
        )

    values = density - threshold

    inside = values >= 0.0

    transitions = np.flatnonzero(
        inside[:-1] != inside[1:]
    )

    surfaces = []

    for index in transitions:
        left = float(radius[index])
        right = float(radius[index + 1])

        left_value = float(values[index])
        right_value = float(values[index + 1])

        if left_value == 0.0:
            root = left

        elif right_value == 0.0:
            root = right

        else:
            root = brentq(
                lambda r: float(
                    evaluator(r) - threshold
                ),
                left,
                right,
                xtol=1e-13,
                rtol=1e-12
            )

        if root <= 0.0:
            continue

        outward = bool(
            inside[index]
            and not inside[index + 1]
        )

        if surfaces:
            previous = surfaces[-1]["radius"]

            if math.isclose(
                root,
                previous,
                rel_tol=1e-10,
                abs_tol=1e-12
            ):
                continue

        surfaces.append({
            "radius": float(root),
            "outward": outward
        })

    if not surfaces:
        raise RuntimeError(
            "No radial isosurface intersections found"
        )

    return surfaces


def spherical_orbital_surface(n):
    extent = probability_radius(
        n,
        0,
        0.99999
    )

    radius = np.linspace(
        0.0,
        extent,
        32769
    )

    def evaluator(r):
        return (
            radial_wavefunction(n, 0, r) ** 2
            / (4.0 * math.pi)
        )

    density = evaluator(radius)

    mass = (
        density
        * 4.0
        * math.pi
        * radius ** 2
        * integration_weights(radius)
    )

    integrated = float(mass.sum())

    if abs(integrated - 1.0) > INTEGRATION_TOLERANCE:
        raise RuntimeError(
            f"Spherical orbital integration failed: {n}s"
        )

    threshold = density_threshold(
        density,
        mass,
        1.0,
        SURFACE_PROBABILITY
    )

    surfaces = radial_surface_crossings(
        radius,
        density,
        threshold,
        evaluator
    )

    for surface in surfaces:
        value = radial_wavefunction(
            n,
            0,
            surface["radius"]
        )

        surface["phase"] = int(
            np.sign(value)
        )

    return surfaces


def mesh_edges(faces):
    edges = np.concatenate((
        faces[:, [0, 1]],
        faces[:, [1, 2]],
        faces[:, [2, 0]]
    ))

    edges = np.sort(
        edges,
        axis=1
    )

    return np.unique(
        edges,
        axis=0,
        return_counts=True
    )


def mesh_components(vertices, faces):
    edges, _ = mesh_edges(faces)

    graph = coo_matrix(
        (
            np.ones(
                len(edges),
                dtype=np.int8
            ),
            (
                edges[:, 0],
                edges[:, 1]
            )
        ),
        shape=(
            len(vertices),
            len(vertices)
        )
    ).tocsr()

    count, labels = connected_components(
        graph,
        directed=False
    )

    return count, labels


def mesh_topology(vertices, faces):
    edges, counts = mesh_edges(faces)

    components, _ = mesh_components(
        vertices,
        faces
    )

    euler = (
        len(vertices)
        - len(edges)
        + len(faces)
    )

    boundary_edges = int(
        np.count_nonzero(counts == 1)
    )

    nonmanifold_edges = int(
        np.count_nonzero(counts > 2)
    )

    return (
        components,
        euler,
        boundary_edges,
        nonmanifold_edges
    )


def compact_mesh(vertices, faces):
    vertices = np.asarray(
        vertices,
        dtype=np.float64
    )

    faces = np.asarray(
        faces,
        dtype=np.int32
    )

    valid = (
        (faces[:, 0] != faces[:, 1])
        & (faces[:, 1] != faces[:, 2])
        & (faces[:, 2] != faces[:, 0])
    )

    faces = faces[valid]

    triangles = vertices[faces]

    areas = np.linalg.norm(
        np.cross(
            triangles[:, 1] - triangles[:, 0],
            triangles[:, 2] - triangles[:, 0]
        ),
        axis=1
    )

    faces = faces[areas > 1e-24]

    if len(faces) == 0:
        raise ValueError(
            "Empty surface after mesh compaction"
        )

    canonical = np.sort(
        faces,
        axis=1
    )

    _, unique_indices = np.unique(
        canonical,
        axis=0,
        return_index=True
    )

    faces = faces[
        np.sort(unique_indices)
    ]

    used, inverse = np.unique(
        faces.ravel(),
        return_inverse=True
    )

    return (
        vertices[used],
        inverse.reshape(-1, 3).astype(np.int32)
    )


def mesh_sample_points(vertices, faces):
    triangles = vertices[faces]

    centers = triangles.mean(
        axis=1
    )

    edges, _ = mesh_edges(faces)

    midpoints = (
        vertices[edges[:, 0]]
        + vertices[edges[:, 1]]
    ) / 2.0

    return np.concatenate((
        vertices,
        centers,
        midpoints
    ))


def geometric_error(
    original_vertices,
    original_faces,
    reduced_vertices,
    reduced_faces
):
    original = mesh_sample_points(
        original_vertices,
        original_faces
    )

    reduced = mesh_sample_points(
        reduced_vertices,
        reduced_faces
    )

    extent = np.linalg.norm(
        np.ptp(
            original_vertices,
            axis=0
        )
    )

    if extent <= 0.0:
        raise ValueError(
            "Invalid geometric extent"
        )

    original_tree = cKDTree(original)
    reduced_tree = cKDTree(reduced)

    forward, _ = reduced_tree.query(
        original,
        k=1
    )

    backward, _ = original_tree.query(
        reduced,
        k=1
    )

    error = max(
        float(np.max(forward)),
        float(np.max(backward))
    )

    return error / extent


def simplify_component(
    vertices,
    faces,
    target_triangles
):
    vertices, faces = compact_mesh(
        vertices,
        faces
    )

    original_count = len(faces)

    if original_count <= target_triangles:
        return vertices, faces, 0.0

    original_topology = mesh_topology(
        vertices,
        faces
    )

    center = vertices.mean(
        axis=0
    )

    extent = float(
        np.max(
            np.ptp(
                vertices,
                axis=0
            )
        )
    )

    if extent <= 0.0:
        raise ValueError(
            "Invalid component extent"
        )

    normalized = (
        vertices - center
    ) / extent

    target = min(
        original_count,
        max(32, target_triangles)
    )

    while target < original_count:
        reduced_vertices, reduced_faces = (
            fast_simplification.simplify(
                np.ascontiguousarray(
                    normalized,
                    dtype=np.float64
                ),
                np.ascontiguousarray(
                    faces,
                    dtype=np.int32
                ),
                target_count=int(target),
                agg=5.0
            )
        )

        if len(reduced_faces) == 0:
            target = min(
                original_count,
                max(target + 1, int(target * 1.5))
            )
            continue

        reduced_vertices = (
            reduced_vertices * extent
            + center
        )

        reduced_vertices, reduced_faces = compact_mesh(
            reduced_vertices,
            reduced_faces
        )

        topology = mesh_topology(
            reduced_vertices,
            reduced_faces
        )

        if topology == original_topology:
            error = geometric_error(
                vertices,
                faces,
                reduced_vertices,
                reduced_faces
            )

            if error <= MAX_GEOMETRIC_ERROR:
                return (
                    reduced_vertices,
                    reduced_faces,
                    error
                )

        target = min(
            original_count,
            max(
                target + 1,
                int(target * 1.5)
            )
        )

    return vertices, faces, 0.0


def simplify_mesh(
    vertices,
    faces,
    target_triangles
):
    vertices, faces = compact_mesh(
        vertices,
        faces
    )

    original_count = len(faces)

    if original_count <= target_triangles:
        return vertices, faces, 0.0

    count, labels = mesh_components(
        vertices,
        faces
    )

    result_vertices = []
    result_faces = []

    offset = 0
    maximum_error = 0.0

    face_labels = labels[
        faces[:, 0]
    ]

    for component in range(count):
        component_faces = faces[
            face_labels == component
        ]

        if len(component_faces) == 0:
            continue

        component_vertices, component_faces = (
            compact_mesh(
                vertices,
                component_faces
            )
        )

        proportion = (
            len(component_faces)
            / original_count
        )

        budget = max(
            32,
            int(
                target_triangles
                * proportion
            )
        )

        reduced_vertices, reduced_faces, error = (
            simplify_component(
                component_vertices,
                component_faces,
                budget
            )
        )

        result_vertices.append(
            reduced_vertices
        )

        result_faces.append(
            reduced_faces + offset
        )

        offset += len(reduced_vertices)

        maximum_error = max(
            maximum_error,
            error
        )

    vertices = np.concatenate(
        result_vertices,
        axis=0
    )

    faces = np.concatenate(
        result_faces,
        axis=0
    ).astype(np.int32)

    return (
        vertices,
        faces,
        maximum_error
    )


def geometric_normals(vertices, faces):
    triangles = vertices[faces]

    edges_a = (
        triangles[:, 1]
        - triangles[:, 0]
    )

    edges_b = (
        triangles[:, 2]
        - triangles[:, 0]
    )

    face_normals = np.cross(
        edges_a,
        edges_b
    )

    normals = np.zeros_like(
        vertices,
        dtype=np.float64
    )

    for index in range(3):
        np.add.at(
            normals,
            faces[:, index],
            face_normals
        )

    return normalize_vectors(normals)


def density_normals(
    vertices,
    faces,
    evaluator,
    epsilon
):
    gradients = np.empty_like(
        vertices,
        dtype=np.float64
    )

    for dimension in range(3):
        positive = vertices.copy()
        negative = vertices.copy()

        positive[:, dimension] += epsilon
        negative[:, dimension] -= epsilon

        forward = evaluator(
            positive[:, 0],
            positive[:, 1],
            positive[:, 2]
        )

        backward = evaluator(
            negative[:, 0],
            negative[:, 1],
            negative[:, 2]
        )

        gradients[:, dimension] = (
            forward - backward
        ) / (2.0 * epsilon)

    lengths = np.linalg.norm(
        gradients,
        axis=1
    )

    normals = normalize_vectors(
        -gradients
    )

    invalid = (
        ~np.isfinite(lengths)
        | (lengths <= 1e-30)
    )

    if np.any(invalid):
        fallback = geometric_normals(
            vertices,
            faces
        )

        normals[invalid] = fallback[invalid]

    return normals


def orient_faces(vertices, faces, normals):
    triangles = vertices[faces]

    geometric = np.cross(
        triangles[:, 1] - triangles[:, 0],
        triangles[:, 2] - triangles[:, 0]
    )

    expected = normals[faces].mean(
        axis=1
    )

    alignment = np.einsum(
        "ij,ij->i",
        geometric,
        expected
    )

    reverse = alignment < 0.0

    faces = faces.copy()

    faces[reverse] = (
        faces[reverse][:, [0, 2, 1]]
    )

    return faces


def extract_surface(
    axis,
    density,
    threshold,
    evaluator,
    target_triangles
):
    vertices, faces, _, _ = marching_cubes(
        density.astype(np.float32),
        level=float(threshold),
        allow_degenerate=False,
        gradient_direction="descent"
    )

    grid = np.arange(
        len(axis),
        dtype=np.float64
    )

    vertices = np.column_stack([
        np.interp(
            vertices[:, dimension],
            grid,
            axis
        )
        for dimension in range(3)
    ])

    vertices, faces = compact_mesh(
        vertices,
        faces
    )

    original_triangles = len(faces)

    vertices, faces, error = simplify_mesh(
        vertices,
        faces,
        target_triangles
    )

    epsilon = max(
        float(np.min(np.diff(axis))) * 0.02,
        1e-10
    )

    normals = density_normals(
        vertices,
        faces,
        evaluator,
        epsilon
    )

    faces = orient_faces(
        vertices,
        faces,
        normals
    )

    if not np.all(np.isfinite(vertices)):
        raise ValueError(
            "Invalid surface vertices"
        )

    if not np.all(np.isfinite(normals)):
        raise ValueError(
            "Invalid surface normals"
        )

    lengths = np.linalg.norm(
        normals,
        axis=1
    )

    if not np.allclose(
        lengths,
        1.0,
        atol=1e-5
    ):
        raise ValueError(
            "Invalid surface normal lengths"
        )

    metadata = {
        "original_triangles": original_triangles,
        "stored_triangles": len(faces),
        "geometric_error": float(error),
        "reduction": (
            1.0
            - len(faces) / original_triangles
        )
    }

    return (
        vertices,
        normals,
        faces,
        metadata
    )


def sample_orbital(n, l, index):
    seed = (
        RANDOM_SEED
        + n * 1000
        + l * 100
        + index
    )

    rng = np.random.default_rng(seed)

    radius, cumulative = radial_distribution(
        n,
        l
    )

    radial_samples = np.interp(
        rng.uniform(
            0.0,
            CLOUD_PROBABILITY,
            CLOUD_POINTS
        ),
        cumulative,
        radius
    )

    angular_bound = (
        2.0 * l + 1.0
    ) / (4.0 * math.pi)

    accepted = []
    accepted_count = 0

    while accepted_count < CLOUD_POINTS:
        batch_size = CLOUD_POINTS * 4

        directions = normalize_vectors(
            rng.normal(
                size=(batch_size, 3)
            )
        )

        angular = angular_wavefunction(
            l,
            index,
            directions[:, 0],
            directions[:, 1],
            directions[:, 2]
        )

        probability = np.clip(
            angular ** 2 / angular_bound,
            0.0,
            1.0
        )

        mask = (
            rng.random(batch_size)
            < probability
        )

        selected = directions[mask]

        if len(selected):
            accepted.append(selected)
            accepted_count += len(selected)

    directions = np.concatenate(
        accepted,
        axis=0
    )[:CLOUD_POINTS]

    return (
        directions
        * radial_samples[:, None]
    )


def fibonacci_directions(count):
    if count <= 0:
        return np.empty((0, 3))

    index = np.arange(
        count,
        dtype=np.float64
    )

    z = 1.0 - 2.0 * (
        index + 0.5
    ) / count

    angle = index * math.pi * (
        3.0 - math.sqrt(5.0)
    )

    radius = np.sqrt(
        np.maximum(
            0.0,
            1.0 - z * z
        )
    )

    return np.column_stack((
        radius * np.cos(angle),
        radius * np.sin(angle),
        z
    ))


def build_density_evaluator(orbitals):
    groups = {}

    for orbital in orbitals:
        if orbital["electrons"] <= 0:
            continue

        key = (
            orbital["n"],
            orbital["l"],
            orbital["scale"]
        )

        groups.setdefault(
            key,
            []
        ).append(orbital)

    components = []

    for (n, l, scale), group in groups.items():
        degeneracy = 2 * l + 1

        occupations = {
            orbital["electrons"]
            for orbital in group
        }

        spherical = (
            len(group) == degeneracy
            and len(occupations) == 1
        )

        components.append({
            "n": n,
            "l": l,
            "scale": scale,
            "orbitals": group,
            "spherical": spherical,
            "occupation": sum(
                orbital["electrons"]
                for orbital in group
            )
        })

    def evaluator(x, y, z):
        radius = np.sqrt(
            x * x + y * y + z * z
        )

        safe_radius = np.where(
            radius > 0.0,
            radius,
            1.0
        )

        ux = x / safe_radius
        uy = y / safe_radius
        uz = z / safe_radius

        density = np.zeros_like(
            radius,
            dtype=np.float64
        )

        for component in components:
            n = component["n"]
            l = component["l"]
            scale = component["scale"]

            radial = (
                radial_wavefunction(
                    n,
                    l,
                    radius / scale
                ) ** 2
                / scale ** 3
            )

            if component["spherical"]:
                density += (
                    radial
                    * component["occupation"]
                    / (4.0 * math.pi)
                )

            else:
                angular_density = np.zeros_like(
                    radius,
                    dtype=np.float64
                )

                for orbital in component["orbitals"]:
                    angular = angular_wavefunction(
                        l,
                        orbital["index"],
                        ux,
                        uy,
                        uz
                    )

                    angular_density += (
                        orbital["electrons"]
                        * angular ** 2
                    )

                density += (
                    radial
                    * angular_density
                )

        return density

    spherical = all(
        component["spherical"]
        for component in components
    )

    return evaluator, spherical


class GeometryCatalog:
    def __init__(self):
        self.resources = []
        self.cache = {}
        self.cloud_cache = {}

        self.sphere_id = self.register(
            ("sphere",),
            name="Unit sphere",
            geometry_type="sphere",
            primitive="analytic_sphere",
            parameters={
                "radius": 1.0
            }
        )

    def register(
        self,
        key,
        name,
        geometry_type,
        primitive,
        parameters=None,
        vertices=None,
        normals=None,
        indices=None,
        phase=None
    ):
        if key in self.cache:
            return self.cache[key]

        geometry_id = len(
            self.resources
        ) + 1

        resource = {
            "geometry_id": geometry_id,
            "name": name,
            "type": geometry_type,
            "primitive": primitive,
            "parameters": parameters or {},
            "vertices": (
                serialize_array(vertices)
                if vertices is not None
                else []
            ),
            "normals": (
                serialize_array(normals)
                if normals is not None
                else []
            ),
            "indices": (
                serialize_array(indices)
                if indices is not None
                else []
            ),
            "phase": (
                serialize_array(phase)
                if phase is not None
                else []
            )
        }

        self.resources.append(resource)

        self.cache[key] = geometry_id

        return geometry_id

    def orbital_surface(self, n, l, index):
        key = (
            "orbital_surface",
            n,
            l,
            index
        )

        if key in self.cache:
            return self.cache[key]

        name = (
            f"{n}{ORBITAL_NAMES[l][index]}"
        )

        if l == 0:
            return self.register(
                key,
                name=name,
                geometry_type="orbital_surface",
                primitive="analytic_spheres",
                parameters={
                    "sphere_id": self.sphere_id,
                    "containment": SURFACE_PROBABILITY,
                    "surfaces": spherical_orbital_surface(n)
                }
            )

        extent = probability_radius(
            n,
            l,
            0.9999
        ) * 1.05

        def wavefunction(x, y, z):
            return evaluate_wavefunction(
                n,
                l,
                index,
                x,
                y,
                z
            )

        def evaluator(x, y, z):
            return wavefunction(
                x,
                y,
                z
            ) ** 2

        axis, density, mass, error = density_grid(
            evaluator,
            extent,
            1.0,
            1.0
        )

        threshold = density_threshold(
            density,
            mass,
            1.0,
            SURFACE_PROBABILITY
        )

        vertices, normals, faces, metadata = (
            extract_surface(
                axis,
                density,
                threshold,
                evaluator,
                ORBITAL_TRIANGLES
            )
        )

        phase = np.sign(
            wavefunction(
                vertices[:, 0],
                vertices[:, 1],
                vertices[:, 2]
            )
        ).astype(np.int8)

        parameters = {
            "containment": SURFACE_PROBABILITY,
            "integration_error": error,
            "coordinate_system": "normalized",
            **metadata
        }

        return self.register(
            key,
            name=name,
            geometry_type="orbital_surface",
            primitive="triangles",
            parameters=parameters,
            vertices=vertices,
            normals=normals,
            indices=faces,
            phase=phase
        )

    def cloud_points(self, n, l, index):
        key = (
            n,
            l,
            index
        )

        if key not in self.cloud_cache:
            self.cloud_cache[key] = sample_orbital(
                n,
                l,
                index
            )

        return self.cloud_cache[key]

    def orbital_cloud(self, n, l, index):
        key = (
            "orbital_cloud",
            n,
            l,
            index
        )

        if key in self.cache:
            return self.cache[key]

        points = self.cloud_points(
            n,
            l,
            index
        )

        return self.register(
            key,
            name=f"{n}{ORBITAL_NAMES[l][index]} cloud",
            geometry_type="orbital_cloud",
            primitive="points",
            parameters={
                "containment": CLOUD_PROBABILITY,
                "coordinate_system": "normalized"
            },
            vertices=points
        )

    def orbital_markers(self, n, l, index):
        key = (
            "orbital_markers",
            n,
            l,
            index
        )

        if key in self.cache:
            return self.cache[key]

        cloud = self.cloud_points(
            n,
            l,
            index
        )

        mean_radius = (
            3.0 * n * n
            - l * (l + 1)
        ) / 2.0

        distances = np.abs(
            np.linalg.norm(
                cloud,
                axis=1
            ) - mean_radius
        )

        first = cloud[
            np.argmin(distances)
        ]

        positions = np.array([
            first,
            -first
        ])

        return self.register(
            key,
            name=f"{n}{ORBITAL_NAMES[l][index]} markers",
            geometry_type="orbital_markers",
            primitive="sphere_instances",
            parameters={
                "sphere_id": self.sphere_id,
                "capacity": 2,
                "coordinate_system": "normalized"
            },
            vertices=positions
        )

    def nuclear_markers(self, protons, neutrons):
        key = (
            "nuclear_markers",
            protons,
            neutrons
        )

        if key in self.cache:
            return self.cache[key]

        count = protons + neutrons

        if protons <= 0 or neutrons < 0:
            raise ValueError(
                "Invalid nuclear composition"
            )

        if count == 1:
            positions = np.zeros(
                (1, 3)
            )

        else:
            directions = fibonacci_directions(
                count
            )

            radial = (
                (
                    np.arange(count)
                    + 0.5
                ) / count
            ) ** (1.0 / 3.0)

            positions = (
                directions
                * radial[:, None]
            )

            positions -= positions.mean(
                axis=0
            )

            rms = math.sqrt(
                float(
                    np.mean(
                        np.sum(
                            positions ** 2,
                            axis=1
                        )
                    )
                )
            )

            if rms > 0.0:
                positions /= rms

        proton_indices = set(
            np.floor(
                (
                    np.arange(protons)
                    + 0.5
                ) * count / protons
            ).astype(int)
        )

        particle_types = [
            "proton" if index in proton_indices
            else "neutron"
            for index in range(count)
        ]

        return self.register(
            key,
            name=f"Nuclear markers {protons}-{neutrons}",
            geometry_type="nuclear_markers",
            primitive="sphere_instances",
            parameters={
                "sphere_id": self.sphere_id,
                "particle_types": particle_types,
                "coordinate_system": "normalized_rms"
            },
            vertices=positions
        )

    def total_density(self, orbitals):
        occupied = [
            orbital
            for orbital in orbitals
            if orbital["electrons"] > 0
        ]

        if not occupied:
            return None

        key = (
            "total_density",
            tuple(
                (
                    orbital["n"],
                    orbital["l"],
                    orbital["index"],
                    orbital["electrons"],
                    round(
                        orbital["scale"],
                        12
                    )
                )
                for orbital in occupied
            )
        )

        if key in self.cache:
            return self.cache[key]

        expected = sum(
            orbital["electrons"]
            for orbital in occupied
        )

        if len(occupied) == 1:
            orbital = occupied[0]

            return self.register(
                key,
                name="Single orbital density",
                geometry_type="total_density",
                primitive="geometry_reference",
                parameters={
                    "geometry_id": orbital["surface_id"],
                    "scale": orbital["scale"],
                    "rotation": orbital["rotation"],
                    "containment": SURFACE_PROBABILITY,
                    "use_phase": False
                }
            )

        extent = max(
            probability_radius(
                orbital["n"],
                orbital["l"],
                0.9999
            ) * orbital["scale"]
            for orbital in occupied
        ) * 1.05

        minimum_scale = min(
            orbital["scale"]
            for orbital in occupied
        )

        evaluator, spherical = build_density_evaluator(
            occupied
        )

        if spherical:
            return self.spherical_total_density(
                key,
                evaluator,
                extent,
                minimum_scale,
                expected
            )

        return self.spatial_total_density(
            key,
            evaluator,
            extent,
            minimum_scale,
            expected
        )

    def spherical_total_density(
        self,
        key,
        evaluator,
        extent,
        minimum_scale,
        expected
    ):
        radius = np.concatenate((
            [0.0],
            np.geomspace(
                minimum_scale * 1e-6,
                extent,
                16384
            )
        ))

        def radial_evaluator(r):
            return evaluator(
                r,
                np.zeros_like(r),
                np.zeros_like(r)
            )

        density = radial_evaluator(radius)

        mass = (
            density
            * 4.0
            * math.pi
            * radius ** 2
            * integration_weights(radius)
        )

        integrated = float(
            mass.sum()
        )

        error = abs(
            integrated - expected
        ) / expected

        if error > INTEGRATION_TOLERANCE:
            raise RuntimeError(
                "Spherical density integration failed: "
                f"relative error={error:.6f}"
            )

        threshold = density_threshold(
            density,
            mass,
            expected,
            SURFACE_PROBABILITY
        )

        surfaces = radial_surface_crossings(
            radius,
            density,
            threshold,
            radial_evaluator
        )

        return self.register(
            key,
            name="Spherical total density",
            geometry_type="total_density",
            primitive="analytic_spheres",
            parameters={
                "sphere_id": self.sphere_id,
                "surfaces": surfaces,
                "containment": SURFACE_PROBABILITY,
                "integration_error": error,
                "coordinate_system": "angstrom"
            }
        )

    def spatial_total_density(
        self,
        key,
        evaluator,
        extent,
        minimum_scale,
        expected
    ):
        axis, density, mass, error = density_grid(
            evaluator,
            extent,
            minimum_scale,
            expected
        )

        threshold = density_threshold(
            density,
            mass,
            expected,
            SURFACE_PROBABILITY
        )

        vertices, normals, faces, metadata = (
            extract_surface(
                axis,
                density,
                threshold,
                evaluator,
                DENSITY_TRIANGLES
            )
        )

        parameters = {
            "containment": SURFACE_PROBABILITY,
            "integration_error": error,
            "coordinate_system": "angstrom",
            **metadata
        }

        return self.register(
            key,
            name="Total electronic density",
            geometry_type="total_density",
            primitive="triangles",
            parameters=parameters,
            vertices=vertices,
            normals=normals,
            indices=faces
        )