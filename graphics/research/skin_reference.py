"""Offline reference for native-index skin provenance and stylised diffuse LUT."""
import numpy as np

# Palette slots, not resource IDs: the initializer flattens 12 groups.
ORGANIC_SLOTS = frozenset(range(6))
CAST_SLOTS = frozenset(range(55, 58))


def skin_mask(indices, writes, *, complete=False):
    """Writes: (start, count, source_slots, verified_stage).

    Stage is 'organic', 'cast', or unknown. Output is two coverage channels,
    not a filterable categorical ID. Only a certified complete generation
    is eligible; this reference is not native writer coverage evidence.
    """
    indices = np.asarray(indices)
    if indices.dtype != np.uint8 or indices.ndim != 2 or not indices.size:
        raise ValueError('expected unpacked 8-bit index image')
    tags = np.zeros((256, 2), dtype=np.uint8)
    if not complete:
        return tags[indices]
    for start, count, slots, stage in writes:
        if not (0 <= start < 256 and 0 < count <= 256-start):
            raise ValueError('palette write out of bounds')
        slots = tuple(slots)
        organic = (stage == 'organic' and start == 128 and count == 64 and
                   len(slots) == 2 and all(s in ORGANIC_SLOTS for s in slots))
        cast = (stage == 'cast' and start == 160 and count == 32 and
                len(slots) == 2 and all(s in CAST_SLOTS for s in slots))
        tags[start:start+count] = (255*organic, 255*cast)
    return tags[indices]


def diffuse_lut(width=128, height=16):
    """RGB diffuse response of a normal-distribution convolution on a sphere.

    Spread is artistic, not recovered curvature or physical scattering.
    Integrate Lambert over a Gaussian angular distribution, normalized at N.L=1.
    Red spreads further than green or blue. Row zero is exactly Lambert.
    """
    if width < 2 or height < 2:
        raise ValueError('LUT requires two samples per axis')
    ndl = np.linspace(-1., 1., width)
    # Quadrature in cos(theta) avoids the spherical area Jacobian.
    z, w = np.polynomial.legendre.leggauss(64)
    z, w = (z+1)*.5, w*.5
    theta = np.arccos(z)
    phi = np.arange(128)*2*np.pi/128
    lambert = np.maximum(0., ndl[:,None,None]*z[None,:,None] +
        np.sqrt(np.maximum(0.,1-ndl**2))[:,None,None]*np.sqrt(1-z*z)[None,:,None]*np.cos(phi)[None,None,:]).mean(2)
    table = np.empty((height,width,3), dtype=np.float64)
    table[0] = np.maximum(0.,ndl)[:,None]
    for j in range(1,height):
        spread = j/(height-1)
        for c, degrees in enumerate((40.,24.,14.)):
            sigma = np.deg2rad(degrees)*spread
            weights = w*np.exp(-.5*(theta/sigma)**2)
            table[j,:,c] = lambert@weights/(z@weights)
    return np.clip(table,0,1)


def response(ndl, ndv, lookup, mask, amount, rim):
    """Per-light response; no specular or self-emission added."""
    lambert = max(0., min(1.,ndl))
    weight = np.clip(mask,0,1)*np.clip(amount,0,1)
    edge = (1-np.clip(ndv,0,1))**3 * lambert * np.clip(rim,0,1)
    return np.clip(lambert + weight*(np.clip(lookup+edge,0,1)-lambert),0,1)


def dual_response(ndl, ndv, lookup, weights, organic_amount, organic_rim, cast_amount, cast_rim):
    """Per-light response, independent coverage, neutral CAST diffuse/rim.

    CAST uses the narrowest (blue) LUT profile replicated to RGB, not an
    extra specular lobe. The caller chooses both spread profiles separately.
    """
    w = np.clip(np.asarray(weights, dtype=float), 0, 1)
    w /= max(1., float(w.sum()))
    lambert = max(0., min(1., ndl))
    organic = response(ndl, ndv, np.asarray(lookup[0]), 1, organic_amount, organic_rim)
    cast = response(ndl, ndv, np.repeat(lookup[1][2], 3), 1, cast_amount, cast_rim)
    return np.clip(lambert*(1-w.sum()) + w[0]*organic + w[1]*cast, 0, 1)
