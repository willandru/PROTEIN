from functools import lru_cache
import math
import re

import numpy as np
from scipy.integrate import cumulative_trapezoid
from scipy.special import eval_genlaguerre, gammaln


BOHR_RADIUS = 0.529177210903

SUBSHELL_LETTERS = "spdf"

ORBITAL_NAMES = {
    0: ("s",),
    1: ("px", "py", "pz"),
    2: ("dxy", "dyz", "dz2", "dxz", "dx2-y2"),
    3: (
        "fy3x2-y2",
        "fxyz",
        "fyz2",
        "fz3",
        "fxz2",
        "fzx2-y2",
        "fx3-3xy2"
    )
}

NOBLE_GASES = {
    "He": "1s2",
    "Ne": "1s2 2s2 2p6",
    "Ar": "1s2 2s2 2p6 3s2 3p6",
    "Kr": "1s2 2s2 2p6 3s2 3p6 3d10 4s2 4p6",
    "Xe": (
        "1s2 2s2 2p6 3s2 3p6 3d10 "
        "4s2 4p6 4d10 5s2 5p6"
    )
}


def parse_configuration(configuration):
    text = str(configuration)

    for symbol, expanded in NOBLE_GASES.items():
        text = text.replace(f"[{symbol}]", expanded)

    text = text.replace("^", "")

    matches = re.findall(
        r"(\d+)([spdf])(\d*)",
        text
    )

    result = {}

    for n, letter, occupation in matches:
        n = int(n)
        l = SUBSHELL_LETTERS.index(letter)
        occupation = int(occupation or 1)

        capacity = 2 * (2 * l + 1)

        if not 0 <= l < n:
            raise ValueError(
                f"Invalid subshell: {n}{letter}"
            )

        if not 0 <= occupation <= capacity:
            raise ValueError(
                f"Invalid occupation: {n}{letter}"
            )

        result[(n, l)] = occupation

    return dict(sorted(result.items()))


def ionic_configuration(configuration, charge):
    result = {
        key: occupation
        for key, occupation in configuration.items()
        if occupation > 0
    }

    if charge > 0:
        for _ in range(charge):
            if not result:
                raise ValueError(
                    "No electrons to remove"
                )

            key = max(
                result,
                key=lambda k: (k[0], k[1])
            )

            result[key] -= 1

            if result[key] == 0:
                del result[key]

    elif charge < 0:
        order = sorted(
            (
                (n, l)
                for n in range(1, 9)
                for l in range(min(n, 4))
            ),
            key=lambda k: (k[0] + k[1], k[0])
        )

        for _ in range(-charge):
            for n, l in order:
                capacity = 2 * (2 * l + 1)

                if result.get((n, l), 0) < capacity:
                    result[(n, l)] = (
                        result.get((n, l), 0) + 1
                    )

                    break

            else:
                raise ValueError(
                    "Configuration exceeds supported orbitals"
                )

    return dict(sorted(result.items()))


def complete_configuration(configuration, reference):
    keys = set(configuration) | set(reference)

    return {
        key: configuration.get(key, 0)
        for key in sorted(keys)
    }


def effective_charge(z, configuration, n, l):
    shielding = 0.0

    for (other_n, other_l), occupation in configuration.items():
        count = occupation

        if (other_n, other_l) == (n, l):
            count = max(0, count - 1)

        if count <= 0:
            continue

        if l <= 1:
            if other_n == n and other_l <= 1:
                coefficient = 0.30 if n == 1 else 0.35

            elif other_n == n - 1:
                coefficient = 0.85

            elif other_n < n - 1:
                coefficient = 1.0

            else:
                coefficient = 0.0

        else:
            if (other_n, other_l) == (n, l):
                coefficient = 0.35

            elif other_n < n:
                coefficient = 1.0

            elif other_n == n and other_l < l:
                coefficient = 1.0

            else:
                coefficient = 0.0

        shielding += coefficient * count

    zeff = z - shielding

    if zeff <= 0:
        raise ValueError(
            f"Nonpositive effective charge: "
            f"Z={z}, n={n}, l={l}"
        )

    return zeff


def orbital_occupations(l, electrons):
    degeneracy = 2 * l + 1

    if not 0 <= electrons <= 2 * degeneracy:
        raise ValueError(
            "Invalid subshell occupation"
        )

    occupations = []

    for index in range(degeneracy):
        up = int(index < electrons)
        down = int(index + degeneracy < electrons)

        occupations.append(up + down)

    return occupations


def radial_wavefunction(n, l, u):
    u = np.asarray(u, dtype=np.float64)

    rho = 2.0 * u / n

    log_normalization = (
        3.0 * math.log(2.0 / n)
        + gammaln(n - l)
        - math.log(2.0 * n)
        - gammaln(n + l + 1)
    )

    normalization = math.exp(
        0.5 * log_normalization
    )

    polynomial = eval_genlaguerre(
        n - l - 1,
        2 * l + 1,
        rho
    )

    return (
        normalization
        * np.exp(-rho / 2.0)
        * rho ** l
        * polynomial
    )


@lru_cache(maxsize=None)
def radial_distribution(n, l):
    maximum = 30.0 * n * n

    u = np.linspace(
        0.0,
        maximum,
        16385
    )

    wavefunction = radial_wavefunction(
        n,
        l,
        u
    )

    probability = u * u * wavefunction ** 2

    cumulative = cumulative_trapezoid(
        probability,
        u,
        initial=0.0
    )

    normalization = float(cumulative[-1])

    if abs(normalization - 1.0) > 1e-4:
        raise ValueError(
            f"Radial normalization failed: {n}, {l}"
        )

    cumulative /= normalization

    return u, cumulative


def probability_radius(n, l, probability):
    if not 0.0 < probability < 1.0:
        raise ValueError(
            "Invalid probability"
        )

    u, cumulative = radial_distribution(n, l)

    return float(
        np.interp(probability, cumulative, u)
    )


def radial_properties(n, l, scale):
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
    x, y, z = np.broadcast_arrays(x, y, z)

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
            math.sqrt(15.0 / (4.0 * math.pi)) * x * y,

            math.sqrt(15.0 / (4.0 * math.pi)) * y * z,

            math.sqrt(5.0 / (16.0 * math.pi))
            * (3.0 * z * z - 1.0),

            math.sqrt(15.0 / (4.0 * math.pi)) * x * z,

            math.sqrt(15.0 / (16.0 * math.pi))
            * (x * x - y * y)
        )

        return functions[index]

    if l == 3:
        functions = (
            math.sqrt(35.0 / (32.0 * math.pi))
            * y * (3.0 * x * x - y * y),

            math.sqrt(105.0 / (4.0 * math.pi))
            * x * y * z,

            math.sqrt(21.0 / (32.0 * math.pi))
            * y * (5.0 * z * z - 1.0),

            math.sqrt(7.0 / (16.0 * math.pi))
            * z * (5.0 * z * z - 3.0),

            math.sqrt(21.0 / (32.0 * math.pi))
            * x * (5.0 * z * z - 1.0),

            math.sqrt(105.0 / (16.0 * math.pi))
            * z * (x * x - y * y),

            math.sqrt(35.0 / (32.0 * math.pi))
            * x * (x * x - 3.0 * y * y)
        )

        return functions[index]

    raise ValueError(
        f"Unsupported angular momentum: {l}"
    )


def evaluate_wavefunction(n, l, index, x, y, z, scale=1.0):
    x, y, z = np.broadcast_arrays(x, y, z)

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


def combined_radial_properties(
    components,
    include_empty=False
):
    weighted = [
        (component, component["electrons"])
        for component in components
        if component["electrons"] > 0
    ]

    if not weighted and include_empty:
        weighted = [
            (component, 1)
            for component in components
        ]

    total = sum(
        weight
        for _, weight in weighted
    )

    if total == 0:
        return {
            "mean": None,
            "rms": None,
            "r90": None,
            "r95": None,
            "r99": None
        }

    mean = 0.0
    mean_square = 0.0
    maximum = 0.0

    for component, occupation in weighted:
        n = component["n"]
        l = component["l"]
        scale = component["scale"]

        weight = occupation / total

        properties = radial_properties(
            n,
            l,
            scale
        )

        mean += weight * properties["mean"]

        mean_square += (
            weight * properties["rms"] ** 2
        )

        maximum = max(
            maximum,
            probability_radius(
                n,
                l,
                0.99999
            ) * scale
        )

    minimum_scale = min(
        component["scale"]
        for component, _ in weighted
    )

    radius = np.concatenate((
        [0.0],
        np.geomspace(
            minimum_scale * 1e-6,
            maximum,
            8192
        )
    ))

    cumulative = np.zeros_like(radius)

    for component, occupation in weighted:
        u, cdf = radial_distribution(
            component["n"],
            component["l"]
        )

        cumulative += (
            occupation / total
            * np.interp(
                radius / component["scale"],
                u,
                cdf
            )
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