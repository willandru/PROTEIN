import math
from functools import lru_cache

import numpy as np

from numpy.polynomial.legendre import leggauss
from scipy.integrate import cumulative_trapezoid
from scipy.special import lpmv, gammaln

from atomic_orbitals import (
    radial_wavefunction,
    angular_wavefunction,
    occupied_orbitals,
    orbital_extent
)


COULOMB_CONSTANT = 14.3996454784255

RADIAL_RESOLUTION = 8193
POLAR_RESOLUTION = 24
AZIMUTHAL_RESOLUTION = 48
MAX_MULTIPOLE_ORDER = 6

PROFILE_RELATIVE_TOLERANCE = 0.002
PROFILE_ABSOLUTE_TOLERANCE = 1e-8
PROFILE_INITIAL_SAMPLES = 33
PROFILE_MAX_SAMPLES = 8193


def real_harmonic(l, m, cos_theta, phi):
    order = abs(m)

    normalization = math.sqrt(
        (2 * l + 1) / (4 * math.pi)
        * math.exp(
            gammaln(l - order + 1)
            - gammaln(l + order + 1)
        )
    )

    result = (
        normalization
        * lpmv(order, l, cos_theta)
    )

    if m > 0:
        result = (
            result
            * math.sqrt(2.0)
            * np.cos(order * phi)
        )

    elif m < 0:
        result = (
            result
            * math.sqrt(2.0)
            * np.sin(order * phi)
        )

    return result


def electronic_signature(orbitals):
    return tuple(sorted(
        (
            orbital["n"],
            orbital["l"],
            orbital["index"],
            orbital["electrons"],
            round(orbital["scale"], 12)
        )
        for orbital in orbitals
        if orbital["electrons"] > 0
    ))


def group_orbitals(orbitals):
    groups = {}

    for orbital in occupied_orbitals(orbitals):
        key = (
            orbital["n"],
            orbital["l"],
            orbital["scale"]
        )

        groups.setdefault(key, []).append(orbital)

    return groups


@lru_cache(maxsize=1)
def angular_quadrature():
    mu, weights = leggauss(POLAR_RESOLUTION)

    phi = np.linspace(
        0.0,
        2 * math.pi,
        AZIMUTHAL_RESOLUTION,
        endpoint=False
    )

    mu, phi = np.meshgrid(
        mu, phi, indexing="ij"
    )

    transverse = np.sqrt(
        np.maximum(0.0, 1.0 - mu ** 2)
    )

    weights = (
        weights[:, None]
        * np.ones_like(phi)
        * 2 * math.pi
        / AZIMUTHAL_RESOLUTION
    )

    return (
        transverse * np.cos(phi),
        transverse * np.sin(phi),
        mu,
        mu,
        phi,
        weights
    )


def angular_coefficients(component):
    if component["spherical"]:
        return {
            (0, 0): (
                component["electrons"]
                / math.sqrt(4 * math.pi)
            )
        }

    x, y, z, mu, phi, weights = angular_quadrature()

    density = np.zeros_like(x)

    for orbital in component["orbitals"]:
        angular = angular_wavefunction(
            orbital["l"],
            orbital["index"],
            x, y, z
        )

        density += (
            orbital["electrons"] * angular ** 2
        )

    coefficients = {}

    maximum = min(
        2 * component["l"],
        MAX_MULTIPOLE_ORDER
    )

    for l in range(0, maximum + 1, 2):
        for m in range(-l, l + 1):
            harmonic = real_harmonic(
                l, m, mu, phi
            )

            coefficient = float(
                np.sum(
                    density * harmonic * weights
                )
            )

            if abs(coefficient) > 1e-10:
                coefficients[(l, m)] = coefficient

    return coefficients


class ElectronicDensity:
    def __init__(self, orbitals):
        self.orbitals = occupied_orbitals(orbitals)
        self.groups = group_orbitals(self.orbitals)

        self.electrons = sum(
            orbital["electrons"]
            for orbital in self.orbitals
        )

        self.components = []

        for (n, l, scale), group in self.groups.items():
            occupations = {
                orbital["electrons"]
                for orbital in group
            }

            spherical = (
                len(group) == 2 * l + 1
                and len(occupations) == 1
            )

            component = {
                "n": n,
                "l": l,
                "scale": scale,
                "orbitals": group,
                "spherical": spherical,
                "electrons": sum(
                    orbital["electrons"]
                    for orbital in group
                )
            }

            component["coefficients"] = (
                angular_coefficients(component)
            )

            self.components.append(component)

        self.spherical = all(
            component["spherical"]
            for component in self.components
        )

        self.extent = orbital_extent(
            self.orbitals,
            probability=0.99999
        )

        self.minimum_scale = min(
            (
                orbital["scale"]
                for orbital in self.orbitals
            ),
            default=None
        )

    def __call__(self, x, y, z):
        x, y, z = np.broadcast_arrays(x, y, z)

        radius = np.sqrt(
            x * x + y * y + z * z
        )

        safe = np.where(radius > 0, radius, 1.0)

        ux = x / safe
        uy = y / safe
        uz = z / safe

        density = np.zeros_like(
            radius,
            dtype=np.float64
        )

        for component in self.components:
            scale = component["scale"]

            radial = (
                radial_wavefunction(
                    component["n"],
                    component["l"],
                    radius / scale
                ) ** 2 / scale ** 3
            )

            if component["spherical"]:
                density += (
                    radial
                    * component["electrons"]
                    / (4 * math.pi)
                )

                continue

            angular_density = np.zeros_like(radius)

            for orbital in component["orbitals"]:
                angular = angular_wavefunction(
                    orbital["l"],
                    orbital["index"],
                    ux, uy, uz
                )

                angular_density += (
                    orbital["electrons"]
                    * angular ** 2
                )

            density += radial * angular_density

        return density

    def radial_average(self, radius):
        radius = np.asarray(
            radius,
            dtype=np.float64
        )

        result = np.zeros_like(radius)

        for component in self.components:
            scale = component["scale"]

            radial = radial_wavefunction(
                component["n"],
                component["l"],
                radius / scale
            )

            result += (
                component["electrons"]
                * radial ** 2
                / (4 * math.pi * scale ** 3)
            )

        return result

    def multipole_profiles(self, radius):
        radius = np.asarray(
            radius,
            dtype=np.float64
        )

        profiles = {}

        for component in self.components:
            scale = component["scale"]

            radial = (
                radial_wavefunction(
                    component["n"],
                    component["l"],
                    radius / scale
                ) ** 2 / scale ** 3
            )

            for key, coefficient in (
                component["coefficients"].items()
            ):
                if key not in profiles:
                    profiles[key] = np.zeros_like(radius)

                profiles[key] += coefficient * radial

        return profiles


class ElectrostaticPotential:
    def __init__(self, protons, density):
        self.protons = protons
        self.density = density
        self.terms = {}

        self.charge = protons - density.electrons

        if density.electrons == 0:
            self.radius = None
            return

        self.radius = np.geomspace(
            density.minimum_scale * 1e-7,
            density.extent * 2.0,
            RADIAL_RESOLUTION
        )

        r = self.radius

        for component in density.components:
            scale = component["scale"]

            radial_density = (
                radial_wavefunction(
                    component["n"],
                    component["l"],
                    r / scale
                ) ** 2 / scale ** 3
            )

            for (l, m), coefficient in (
                component["coefficients"].items()
            ):
                inner = cumulative_trapezoid(
                    radial_density * r ** (l + 2),
                    r,
                    initial=0.0
                )

                outer = -cumulative_trapezoid(
                    (
                        radial_density
                        * r ** (1 - l)
                    )[::-1],
                    r[::-1],
                    initial=0.0
                )[::-1]

                factor = (
                    coefficient
                    * 4 * math.pi
                    / (2 * l + 1)
                )

                contribution = factor * (
                    inner / r ** (l + 1)
                    + r ** l * outer
                )

                moment = factor * inner[-1]

                key = (l, m)

                if key not in self.terms:
                    self.terms[key] = [
                        np.zeros_like(r),
                        0.0
                    ]

                self.terms[key][0] += contribution
                self.terms[key][1] += moment

    def radial_term(self, l, m, radius):
        radius = np.asarray(
            radius,
            dtype=np.float64
        )

        values, moment = self.terms[(l, m)]

        safe = np.maximum(
            radius,
            self.radius[0]
        )

        result = np.interp(
            safe,
            self.radius,
            values
        )

        result = np.where(
            safe > self.radius[-1],
            moment / safe ** (l + 1),
            result
        )

        if l > 0:
            result = np.where(
                radius < self.radius[0],
                values[0]
                * (radius / self.radius[0]) ** l,
                result
            )

        return result

    def __call__(self, x, y, z):
        x, y, z = np.broadcast_arrays(x, y, z)

        radius = np.sqrt(
            x * x + y * y + z * z
        )

        safe = np.where(radius > 0, radius, 1.0)

        mu = np.clip(z / safe, -1.0, 1.0)
        phi = np.arctan2(y, x)

        electronic = np.zeros_like(radius)

        for l, m in self.terms:
            electronic += (
                self.radial_term(l, m, radius)
                * real_harmonic(l, m, mu, phi)
            )

        voltage = COULOMB_CONSTANT * (
            self.protons / safe - electronic
        )

        return np.where(
            radius > 0,
            voltage,
            np.nan
        )


def compact_profile(radius, values):
    radius = np.asarray(radius, dtype=np.float64)
    values = np.asarray(values, dtype=np.float64)

    if radius.ndim != 1 or radius.shape != values.shape:
        raise ValueError("Invalid radial profile")

    if not np.all(np.diff(radius) > 0):
        raise ValueError("Invalid radial coordinates")

    if not np.all(np.isfinite(values)):
        raise ValueError("Nonfinite radial profile")

    peak = float(np.max(np.abs(values)))

    tolerance = (
        PROFILE_ABSOLUTE_TOLERANCE * peak
        + PROFILE_RELATIVE_TOLERANCE
        * np.abs(values)
    )

    tolerance = np.maximum(
        tolerance,
        1e-30
    )

    selected = np.unique(
        np.linspace(
            0,
            len(radius) - 1,
            min(PROFILE_INITIAL_SAMPLES, len(radius)),
            dtype=np.int64
        )
    )

    while True:
        reconstructed = np.interp(
            radius,
            radius[selected],
            values[selected]
        )

        error = np.abs(
            reconstructed - values
        )

        normalized = error / tolerance

        if normalized.max() <= 1.0:
            break

        additions = []

        for left, right in zip(
            selected[:-1],
            selected[1:]
        ):
            if right - left <= 1:
                continue

            local = normalized[left + 1:right]

            if local.max() > 1.0:
                additions.append(
                    left + 1 + int(np.argmax(local))
                )

        if not additions:
            raise RuntimeError(
                "Radial profile refinement failed"
            )

        selected = np.unique(
            np.concatenate((selected, additions))
        )

        if len(selected) > PROFILE_MAX_SAMPLES:
            raise RuntimeError(
                "Radial profile sample limit exceeded"
            )

    return {
        "radius": radius[selected].tolist(),
        "values": values[selected].tolist(),
        "reference_samples": len(radius),
        "stored_samples": len(selected),
        "maximum_normalized_error": float(
            normalized.max()
        ),
        "maximum_absolute_error": float(
            error.max()
        )
    }


def build_compact_fields(protons, orbitals):
    density = ElectronicDensity(orbitals)
    potential = ElectrostaticPotential(protons, density)

    extent = (
        density.extent
        if density.extent is not None
        else 1.0
    )

    density_terms = []
    potential_terms = []

    if density.electrons > 0:
        radius = np.concatenate((
            [0.0],
            np.geomspace(
                density.minimum_scale * 1e-7,
                extent,
                RADIAL_RESOLUTION - 1
            )
        ))

        for (l, m), values in sorted(
            density.multipole_profiles(radius).items()
        ):
            density_terms.append({
                "l": l,
                "m": m,
                **compact_profile(radius, values)
            })

        for l, m in sorted(potential.terms):
            values = potential.radial_term(
                l, m, radius
            )

            potential_terms.append({
                "l": l,
                "m": m,
                **compact_profile(radius, values)
            })

    return {
        "coordinate_system": "angstrom",
        "density_unit": "electrons/angstrom^3",
        "potential_unit": "volt",
        "harmonic_basis": "real_condon_shortley",
        "interpolation": "linear",
        "extent": float(extent),
        "spherical": density.spherical,
        "protons": protons,
        "electrons": density.electrons,
        "net_charge": potential.charge,
        "nuclear_model": "point_charge",
        "coulomb_constant": COULOMB_CONSTANT,
        "relative_tolerance": PROFILE_RELATIVE_TOLERANCE,
        "absolute_peak_tolerance": PROFILE_ABSOLUTE_TOLERANCE,
        "density_terms": density_terms,
        "electronic_potential_terms": potential_terms
    }