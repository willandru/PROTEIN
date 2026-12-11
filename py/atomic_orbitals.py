from functools import lru_cache
import math

import numpy as np

from scipy.integrate import cumulative_trapezoid
from scipy.special import eval_genlaguerre, gammaln


BOHR_RADIUS = 0.529177210903

RADIAL_SAMPLES = 32769

RADIUS_NAMES = (
    "mean",
    "rms",
    "r90",
    "r95",
    "r99"
)


def validate_quantum_numbers(n, l):
    if n < 1 or not 0 <= l < n:
        raise ValueError(
            f"Invalid quantum numbers: n={n}, l={l}"
        )


def radial_wavefunction(n, l, u):
    validate_quantum_numbers(n, l)

    u = np.asarray(u, dtype=np.float64)
    rho = 2.0 * u / n

    log_norm = (
        3.0 * math.log(2.0 / n)
        + gammaln(n - l)
        - math.log(2.0 * n)
        - gammaln(n + l + 1)
    )

    normalization = math.exp(0.5 * log_norm)

    return (
        normalization
        * np.exp(-rho / 2.0)
        * rho ** l
        * eval_genlaguerre(
            n - l - 1,
            2 * l + 1,
            rho
        )
    )


@lru_cache(maxsize=None)
def radial_distribution(n, l):
    validate_quantum_numbers(n, l)

    radius = np.linspace(
        0.0,
        30.0 * n * n,
        RADIAL_SAMPLES
    )

    radial = radial_wavefunction(n, l, radius)

    probability = radius ** 2 * radial ** 2

    cumulative = cumulative_trapezoid(
        probability,
        radius,
        initial=0.0
    )

    integral = float(cumulative[-1])

    if abs(integral - 1.0) > 1e-4:
        raise RuntimeError(
            f"Radial normalization failed: {n}, {l}"
        )

    cumulative /= integral

    radius.setflags(write=False)
    cumulative.setflags(write=False)

    return radius, cumulative


def probability_radius(n, l, probability):
    if not 0.0 < probability < 1.0:
        raise ValueError("Invalid probability")

    radius, cumulative = radial_distribution(n, l)

    return float(
        np.interp(
            probability,
            cumulative,
            radius
        )
    )


def radial_properties(n, l, scale):
    validate_quantum_numbers(n, l)

    if not math.isfinite(scale) or scale <= 0:
        raise ValueError("Invalid orbital scale")

    mean = (
        3 * n * n - l * (l + 1)
    ) / 2.0

    rms = n * math.sqrt(
        (
            5 * n * n
            + 1
            - 3 * l * (l + 1)
        ) / 2.0
    )

    return {
        "mean": mean * scale,
        "rms": rms * scale,
        "r90": probability_radius(n, l, 0.90) * scale,
        "r95": probability_radius(n, l, 0.95) * scale,
        "r99": probability_radius(n, l, 0.99) * scale
    }


def angular_wavefunction(l, index, x, y, z):
    x, y, z = np.broadcast_arrays(
        x, y, z
    )

    if not 0 <= index < 2 * l + 1:
        raise ValueError("Invalid orbital index")

    if l == 0:
        return np.full_like(
            x,
            1.0 / math.sqrt(4.0 * math.pi),
            dtype=np.float64
        )

    if l == 1:
        factor = math.sqrt(
            3.0 / (4.0 * math.pi)
        )

        return factor * (x, y, z)[index]

    if l == 2:
        functions = (
            lambda: math.sqrt(
                15.0 / (4.0 * math.pi)
            ) * x * y,

            lambda: math.sqrt(
                15.0 / (4.0 * math.pi)
            ) * y * z,

            lambda: math.sqrt(
                5.0 / (16.0 * math.pi)
            ) * (3.0 * z * z - 1.0),

            lambda: math.sqrt(
                15.0 / (4.0 * math.pi)
            ) * x * z,

            lambda: math.sqrt(
                15.0 / (16.0 * math.pi)
            ) * (x * x - y * y)
        )

        return functions[index]()

    if l == 3:
        functions = (
            lambda: math.sqrt(
                35.0 / (32.0 * math.pi)
            ) * y * (3.0 * x * x - y * y),

            lambda: math.sqrt(
                105.0 / (4.0 * math.pi)
            ) * x * y * z,

            lambda: math.sqrt(
                21.0 / (32.0 * math.pi)
            ) * y * (5.0 * z * z - 1.0),

            lambda: math.sqrt(
                7.0 / (16.0 * math.pi)
            ) * z * (5.0 * z * z - 3.0),

            lambda: math.sqrt(
                21.0 / (32.0 * math.pi)
            ) * x * (5.0 * z * z - 1.0),

            lambda: math.sqrt(
                105.0 / (16.0 * math.pi)
            ) * z * (x * x - y * y),

            lambda: math.sqrt(
                35.0 / (32.0 * math.pi)
            ) * x * (x * x - 3.0 * y * y)
        )

        return functions[index]()

    raise ValueError(
        f"Unsupported angular momentum: {l}"
    )


def evaluate_wavefunction(
    n,
    l,
    index,
    x,
    y,
    z,
    scale=1.0
):
    if scale <= 0:
        raise ValueError("Invalid orbital scale")

    x, y, z = np.broadcast_arrays(
        x, y, z
    )

    radius = np.sqrt(
        x * x + y * y + z * z
    )

    safe_radius = np.where(
        radius > 0.0,
        radius,
        1.0
    )

    angular = angular_wavefunction(
        l,
        index,
        x / safe_radius,
        y / safe_radius,
        z / safe_radius
    )

    radial = radial_wavefunction(
        n,
        l,
        radius / scale
    )

    result = (
        radial
        * angular
        / scale ** 1.5
    )

    if l > 0:
        result = np.where(
            radius > 0.0,
            result,
            0.0
        )

    return result


def occupied_orbitals(orbitals):
    return [
        orbital
        for orbital in orbitals
        if orbital["electrons"] > 0
    ]


def orbital_extent(orbitals, probability=0.99999):
    occupied = occupied_orbitals(orbitals)

    if not occupied:
        return None

    return max(
        probability_radius(
            orbital["n"],
            orbital["l"],
            probability
        ) * orbital["scale"]
        for orbital in occupied
    )


def combined_radial_properties(orbitals):
    occupied = occupied_orbitals(orbitals)

    total = sum(
        orbital["electrons"]
        for orbital in occupied
    )

    if total == 0:
        return {
            name: None
            for name in RADIUS_NAMES
        }

    minimum_scale = min(
        orbital["scale"]
        for orbital in occupied
    )

    maximum = orbital_extent(occupied)

    radius = np.concatenate((
        [0.0],
        np.geomspace(
            minimum_scale * 1e-7,
            maximum,
            16384
        )
    ))

    cumulative = np.zeros_like(radius)

    mean = 0.0
    mean_square = 0.0

    for orbital in occupied:
        n = orbital["n"]
        l = orbital["l"]
        scale = orbital["scale"]

        weight = orbital["electrons"] / total

        properties = radial_properties(
            n, l, scale
        )

        mean += weight * properties["mean"]

        mean_square += (
            weight * properties["rms"] ** 2
        )

        u, cdf = radial_distribution(n, l)

        cumulative += weight * np.interp(
            radius / scale,
            u,
            cdf
        )

    return {
        "mean": mean,
        "rms": math.sqrt(mean_square),

        "r90": float(
            np.interp(0.90, cumulative, radius)
        ),

        "r95": float(
            np.interp(0.95, cumulative, radius)
        ),

        "r99": float(
            np.interp(0.99, cumulative, radius)
        )
    }


def orbital_template(l, index):
    identity = np.eye(3)

    if l == 0:
        return 0, identity

    if l == 1:
        rotations = (
            np.array([
                [0, 0, 1],
                [0, 1, 0],
                [-1, 0, 0]
            ]),

            np.array([
                [1, 0, 0],
                [0, 0, 1],
                [0, -1, 0]
            ]),

            identity
        )

        return 2, rotations[index]

    if l == 2:
        angle = math.pi / 4.0

        c = math.cos(angle)
        s = math.sin(angle)

        rotations = {
            0: identity,

            1: np.array([
                [0, 0, 1],
                [1, 0, 0],
                [0, 1, 0]
            ]),

            3: np.array([
                [1, 0, 0],
                [0, 0, -1],
                [0, 1, 0]
            ]),

            4: np.array([
                [c, s, 0],
                [-s, c, 0],
                [0, 0, 1]
            ])
        }

        if index == 2:
            return 2, identity

        return 0, rotations[index]

    return index, identity