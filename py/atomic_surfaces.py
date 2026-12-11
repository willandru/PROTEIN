import math

import numpy as np
import fast_simplification

from scipy.optimize import brentq
from scipy.spatial import cKDTree
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from skimage.measure import marching_cubes


SURFACE_PROBABILITY = 0.90

GRID_RESOLUTIONS = (65, 97, 129, 161, 193)

INTEGRATION_TOLERANCE = 0.015
MAX_GEOMETRIC_ERROR = 0.025

ORBITAL_TRIANGLES = 2400
DENSITY_TRIANGLES = 4800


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


def density_threshold(
    density,
    mass,
    expected,
    probability
):
    values = np.asarray(density).ravel()
    masses = np.asarray(mass).ravel()

    if not 0 < probability < 1:
        raise ValueError("Invalid containment")

    order = np.argsort(values)[::-1]

    cumulative = np.cumsum(masses[order])

    target = expected * probability

    index = int(
        np.searchsorted(cumulative, target)
    )

    if index >= len(order):
        raise RuntimeError(
            "Insufficient integrated density"
        )

    threshold = float(values[order[index]])

    if not math.isfinite(threshold) or threshold <= 0:
        raise RuntimeError("Invalid density threshold")

    containment = float(
        masses[values >= threshold].sum()
        / expected
    )

    return threshold, containment


def density_grid(
    evaluator,
    extent,
    minimum_scale,
    expected,
    probability
):
    last_error = math.inf

    for resolution in GRID_RESOLUTIONS:
        stretch = np.arcsinh(
            extent / minimum_scale
        )

        axis = minimum_scale * np.sinh(
            np.linspace(
                -stretch,
                stretch,
                resolution
            )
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

        if (
            not np.all(np.isfinite(density))
            or np.any(density < 0)
        ):
            raise RuntimeError(
                "Invalid electronic density"
            )

        weights = integration_weights(axis)

        mass = (
            density
            * weights[:, None, None]
            * weights[None, :, None]
            * weights[None, None, :]
        )

        integrated = float(mass.sum())

        last_error = (
            abs(integrated - expected)
            / expected
        )

        if last_error > INTEGRATION_TOLERANCE:
            continue

        threshold, containment = density_threshold(
            density,
            mass,
            expected,
            probability
        )

        boundary = max(
            density[0, :, :].max(),
            density[-1, :, :].max(),
            density[:, 0, :].max(),
            density[:, -1, :].max(),
            density[:, :, 0].max(),
            density[:, :, -1].max()
        )

        if boundary >= threshold:
            continue

        return axis, density, threshold, {
            "resolution": resolution,
            "integration_error": last_error,
            "containment": containment,
            "threshold": threshold
        }

    raise RuntimeError(
        "Density grid did not converge: "
        f"relative error={last_error:.6f}"
    )


def radial_surfaces(
    evaluator,
    extent,
    minimum_scale,
    expected,
    probability=SURFACE_PROBABILITY,
    wavefunction=None
):
    radius = np.concatenate((
        [0.0],
        np.geomspace(
            minimum_scale * 1e-8,
            extent,
            32768
        )
    ))

    density = evaluator(radius)

    mass = (
        density
        * 4 * math.pi
        * radius ** 2
        * integration_weights(radius)
    )

    integrated = float(mass.sum())

    error = (
        abs(integrated - expected)
        / expected
    )

    if error > INTEGRATION_TOLERANCE:
        raise RuntimeError(
            f"Radial integration error: {error}"
        )

    threshold, containment = density_threshold(
        density,
        mass,
        expected,
        probability
    )

    inside = density >= threshold

    if inside[-1]:
        raise RuntimeError(
            "Radial surface exceeds domain"
        )

    transitions = np.flatnonzero(
        inside[:-1] != inside[1:]
    )

    surfaces = []

    for index in transitions:
        root = brentq(
            lambda r: float(
                evaluator(r) - threshold
            ),
            radius[index],
            radius[index + 1]
        )

        if root <= 0:
            continue

        surface = {
            "radius": float(root),
            "outward": bool(inside[index])
        }

        if wavefunction is not None:
            surface["phase"] = int(
                np.sign(wavefunction(root))
            )

        surfaces.append(surface)

    if not surfaces:
        raise RuntimeError(
            "No radial surfaces generated"
        )

    return surfaces, {
        "threshold": threshold,
        "containment": containment,
        "integration_error": error
    }


def mesh_edges(faces):
    edges = np.concatenate((
        faces[:, [0, 1]],
        faces[:, [1, 2]],
        faces[:, [2, 0]]
    ))

    return np.unique(
        np.sort(edges, axis=1),
        axis=0,
        return_counts=True
    )


def mesh_components(vertices, faces):
    edges, _ = mesh_edges(faces)

    graph = coo_matrix(
        (
            np.ones(len(edges)),
            (edges[:, 0], edges[:, 1])
        ),
        shape=(len(vertices), len(vertices))
    ).tocsr()

    return connected_components(
        graph,
        directed=False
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

    triangles = vertices[faces]

    area = np.linalg.norm(
        np.cross(
            triangles[:, 1] - triangles[:, 0],
            triangles[:, 2] - triangles[:, 0]
        ),
        axis=1
    )

    faces = faces[area > 1e-24]

    if len(faces) == 0:
        raise RuntimeError("Empty mesh")

    _, unique = np.unique(
        np.sort(faces, axis=1),
        axis=0,
        return_index=True
    )

    faces = faces[np.sort(unique)]

    used, inverse = np.unique(
        faces.ravel(),
        return_inverse=True
    )

    return (
        vertices[used],
        inverse.reshape(-1, 3).astype(np.int32)
    )


def mesh_topology(vertices, faces):
    edges, counts = mesh_edges(faces)

    components, _ = mesh_components(
        vertices, faces
    )

    return (
        components,
        len(vertices) - len(edges) + len(faces),
        int(np.count_nonzero(counts == 1)),
        int(np.count_nonzero(counts > 2))
    )


def mesh_samples(vertices, faces):
    edges, _ = mesh_edges(faces)

    return np.concatenate((
        vertices,
        vertices[faces].mean(axis=1),
        vertices[edges].mean(axis=1)
    ))


def geometric_error(v1, f1, v2, f2):
    a = mesh_samples(v1, f1)
    b = mesh_samples(v2, f2)

    forward = cKDTree(b).query(a)[0]
    backward = cKDTree(a).query(b)[0]

    extent = np.linalg.norm(
        np.ptp(v1, axis=0)
    )

    return float(
        max(forward.max(), backward.max())
        / max(extent, 1e-30)
    )


def simplify_component(vertices, faces, budget):
    original = len(faces)

    if original <= budget:
        return vertices, faces, 0.0

    topology = mesh_topology(vertices, faces)

    center = vertices.mean(axis=0)

    extent = float(
        np.ptp(vertices, axis=0).max()
    )

    if extent <= 0:
        raise RuntimeError("Degenerate mesh extent")

    normalized = (
        vertices - center
    ) / extent

    target = max(64, budget)

    while target < original:
        reduced_v, reduced_f = (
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

        if len(reduced_f):
            reduced_v = (
                reduced_v * extent + center
            )

            reduced_v, reduced_f = compact_mesh(
                reduced_v, reduced_f
            )

            if mesh_topology(
                reduced_v, reduced_f
            ) == topology:
                error = geometric_error(
                    vertices,
                    faces,
                    reduced_v,
                    reduced_f
                )

                if error <= MAX_GEOMETRIC_ERROR:
                    return reduced_v, reduced_f, error

        target = max(
            target + 1,
            int(target * 1.5)
        )

    return vertices, faces, 0.0


def simplify_mesh(vertices, faces, budget):
    vertices, faces = compact_mesh(
        vertices, faces
    )

    count, labels = mesh_components(
        vertices, faces
    )

    result_v = []
    result_f = []

    offset = 0
    error = 0.0

    for component in range(count):
        selected = faces[
            labels[faces[:, 0]] == component
        ]

        if len(selected) == 0:
            continue

        v, f = compact_mesh(
            vertices, selected
        )

        target = max(
            64,
            int(
                budget * len(f) / len(faces)
            )
        )

        v, f, component_error = simplify_component(
            v, f, target
        )

        result_v.append(v)
        result_f.append(f + offset)

        offset += len(v)

        error = max(
            error, component_error
        )

    return (
        np.concatenate(result_v),
        np.concatenate(result_f),
        error
    )


def density_normals(vertices, evaluator, epsilon):
    gradient = np.empty_like(vertices)

    for dimension in range(3):
        positive = vertices.copy()
        negative = vertices.copy()

        positive[:, dimension] += epsilon
        negative[:, dimension] -= epsilon

        gradient[:, dimension] = (
            evaluator(*positive.T)
            - evaluator(*negative.T)
        ) / (2 * epsilon)

    normals = normalize_vectors(-gradient)

    if not np.allclose(
        np.linalg.norm(normals, axis=1),
        1.0,
        atol=1e-5
    ):
        raise RuntimeError(
            "Invalid density normals"
        )

    return normals


def orient_faces(vertices, faces, normals):
    triangles = vertices[faces]

    geometric = np.cross(
        triangles[:, 1] - triangles[:, 0],
        triangles[:, 2] - triangles[:, 0]
    )

    expected = normals[faces].mean(axis=1)

    reverse = np.einsum(
        "ij,ij->i",
        geometric,
        expected
    ) < 0

    faces = faces.copy()

    faces[reverse] = (
        faces[reverse][:, [0, 2, 1]]
    )

    return faces


def spatial_surface(
    evaluator,
    extent,
    minimum_scale,
    expected,
    budget,
    probability=SURFACE_PROBABILITY
):
    axis, density, threshold, metadata = density_grid(
        evaluator,
        extent,
        minimum_scale,
        expected,
        probability
    )

    vertices, faces, _, _ = marching_cubes(
        density.astype(np.float32),
        level=threshold,
        allow_degenerate=False
    )

    coordinates = np.arange(len(axis))

    vertices = np.column_stack([
        np.interp(
            vertices[:, dimension],
            coordinates,
            axis
        )
        for dimension in range(3)
    ])

    vertices, faces = compact_mesh(
        vertices, faces
    )

    original = len(faces)

    vertices, faces, error = simplify_mesh(
        vertices, faces, budget
    )

    epsilon = max(
        np.min(np.diff(axis)) * 0.02,
        1e-10
    )

    normals = density_normals(
        vertices,
        evaluator,
        epsilon
    )

    faces = orient_faces(
        vertices,
        faces,
        normals
    )

    metadata.update({
        "original_triangles": original,
        "stored_triangles": len(faces),
        "geometric_error": error
    })

    return vertices, normals, faces, metadata