import math

import numpy as np

from atomic_orbitals import (
    radial_distribution,
    angular_wavefunction
)


CLOUD_PROBABILITY = 0.99
POINTS_PER_ELECTRON = 1024
MAX_ORBITAL_POINTS = 2 * POINTS_PER_ELECTRON

RANDOM_SEED = 42


def normalize_vectors(vectors):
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


def sample_orbital(
    n,
    l,
    index,
    count=MAX_ORBITAL_POINTS
):
    if count <= 0:
        return np.empty((0, 3))

    seed = (
        RANDOM_SEED
        + n * 1000
        + l * 100
        + index
    )

    rng = np.random.default_rng(seed)

    radius, cumulative = radial_distribution(
        n, l
    )

    radial_samples = np.interp(
        rng.uniform(
            0.0,
            CLOUD_PROBABILITY,
            count
        ),
        cumulative,
        radius
    )

    angular_bound = (
        2 * l + 1
    ) / (4 * math.pi)

    accepted = []
    accepted_count = 0

    while accepted_count < count:
        batch_size = max(
            1024,
            (count - accepted_count)
            * (2 * l + 1) * 2
        )

        directions = normalize_vectors(
            rng.normal(
                size=(batch_size, 3)
            )
        )

        angular = angular_wavefunction(
            l,
            index,
            *directions.T
        )

        probability = np.clip(
            angular ** 2 / angular_bound,
            0.0,
            1.0
        )

        selected = directions[
            rng.random(batch_size) < probability
        ]

        accepted.append(selected)
        accepted_count += len(selected)

    directions = np.concatenate(
        accepted,
        axis=0
    )[:count]

    points = (
        directions
        * radial_samples[:, None]
    )

    rng.shuffle(points)

    return points


def orbital_markers(n, l, points):
    mean_radius = (
        3 * n * n - l * (l + 1)
    ) / 2.0

    distances = np.abs(
        np.linalg.norm(
            points,
            axis=1
        ) - mean_radius
    )

    first = points[
        np.argmin(distances)
    ]

    return np.array([
        first,
        -first
    ])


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

    transverse = np.sqrt(
        np.maximum(
            0.0,
            1.0 - z * z
        )
    )

    return np.column_stack((
        transverse * np.cos(angle),
        transverse * np.sin(angle),
        z
    ))


def nuclear_markers(protons, neutrons):
    if protons <= 0 or neutrons < 0:
        raise ValueError(
            "Invalid nuclear composition"
        )

    count = protons + neutrons

    if count == 1:
        positions = np.zeros((1, 3))

    else:
        directions = fibonacci_directions(
            count
        )

        radial = (
            (
                np.arange(count) + 0.5
            ) / count
        ) ** (1.0 / 3.0)

        positions = (
            directions * radial[:, None]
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

        if rms > 0:
            positions /= rms

    proton_indices = set(
        np.floor(
            (
                np.arange(protons) + 0.5
            ) * count / protons
        ).astype(int)
    )

    particle_types = [
        "proton"
        if index in proton_indices
        else "neutron"
        for index in range(count)
    ]

    return positions, particle_types