# SPDX-License-Identifier: Apache-2.0
"""Strict big-endian primitive wire encodings for STANAG 4607."""
from __future__ import annotations
from dataclasses import dataclass
from decimal import Decimal, ROUND_HALF_EVEN
from .errors import FormatError, TruncatedDataError

def _width(width:int)->None:
    if width<=0: raise ValueError('width must be positive')

def _slice(data,width,offset=0):
    _width(width)
    if offset<0: raise ValueError('offset must be non-negative')
    view=memoryview(data)
    if offset+width>len(view):
        raise TruncatedDataError(f'need {width} bytes at offset {offset}, only {len(view)-offset} available')
    return view[offset:offset+width]

def decode_uint(data,width,offset=0): return int.from_bytes(_slice(data,width,offset),'big',signed=False)
def decode_int(data,width,offset=0): return int.from_bytes(_slice(data,width,offset),'big',signed=True)

def encode_uint(value,width):
    _width(width)
    if not isinstance(value,int) or isinstance(value,bool): raise TypeError('value must be an integer')
    maximum=(1<<(8*width))-1
    if not 0<=value<=maximum: raise OverflowError(f'unsigned {width}-byte value must be in 0..{maximum}')
    return value.to_bytes(width,'big',signed=False)

def encode_int(value,width):
    _width(width)
    if not isinstance(value,int) or isinstance(value,bool): raise TypeError('value must be an integer')
    bits=8*width; minimum=-(1<<(bits-1)); maximum=(1<<(bits-1))-1
    if not minimum<=value<=maximum: raise OverflowError(f'signed {width}-byte value must be in {minimum}..{maximum}')
    return value.to_bytes(width,'big',signed=True)

def decode_ascii(data,width,offset=0,*,strip=True,padding=b' '):
    if len(padding)!=1: raise ValueError('padding must be one byte')
    raw=bytes(_slice(data,width,offset))
    if strip: raw=raw.rstrip(padding+b'\x00')
    try: return raw.decode('ascii')
    except UnicodeDecodeError as exc: raise FormatError(f'invalid ASCII at offset {offset}') from exc

def encode_ascii(value,width,*,padding=b' '):
    _width(width)
    if len(padding)!=1: raise ValueError('padding must be one byte')
    try: raw=value.encode('ascii')
    except UnicodeEncodeError as exc: raise ValueError('value contains non-ASCII characters') from exc
    if len(raw)>width: raise OverflowError(f'ASCII value requires {len(raw)} bytes; width is {width}')
    return raw.ljust(width,padding)

def get_bit(mask,bit):
    if mask<0 or bit<0: raise ValueError('mask and bit must be non-negative')
    return bool(mask & (1<<bit))

def set_bit(mask,bit,present=True):
    if mask<0 or bit<0: raise ValueError('mask and bit must be non-negative')
    return mask | (1<<bit) if present else mask & ~(1<<bit)

def decode_mask(data,width,offset=0): return decode_uint(data,width,offset)
def encode_mask(mask,width): return encode_uint(mask,width)

def decode_unsigned_binary_angle(raw,bits):
    if bits<=0: raise ValueError('bits must be positive')
    maximum=1<<bits
    if not 0<=raw<maximum: raise ValueError(f'raw angle must be in 0..{maximum-1}')
    return raw*360.0/maximum

def encode_unsigned_binary_angle(degrees,bits):
    if bits<=0: raise ValueError('bits must be positive')
    if not 0.0<=degrees<360.0: raise ValueError('unsigned binary angle must be in [0, 360)')
    scale=1<<bits
    return int(round(degrees*scale/360.0))%scale

def decode_signed_binary_angle(raw,bits):
    if bits<=1: raise ValueError('bits must be at least 2')
    scale=1<<(bits-1)
    if not -scale<=raw<=scale-1: raise ValueError(f'raw angle must be in {-scale}..{scale-1}')
    return raw*180.0/scale

def encode_signed_binary_angle(degrees,bits):
    if bits<=1: raise ValueError('bits must be at least 2')
    if not -180.0<=degrees<180.0: raise ValueError('signed binary angle must be in [-180, 180)')
    scale=1<<(bits-1); raw=int(round(degrees*scale/180.0))
    return min(max(raw,-scale),scale-1)

def decode_scaled_integer(raw,scale): return Decimal(raw)*Decimal(str(scale))
def encode_scaled_integer(value,scale,*,rounding=ROUND_HALF_EVEN):
    scale_d=Decimal(str(scale))
    if scale_d==0: raise ValueError('scale must be non-zero')
    return int((Decimal(str(value))/scale_d).to_integral_value(rounding=rounding))

@dataclass(frozen=True,slots=True)
class ReservedValue:
    raw:int
    meaning:str='unavailable'

def decode_optional_uint(data,width,*,reserved,offset=0):
    raw=decode_uint(data,width,offset)
    return None if raw==reserved.raw else raw

def encode_optional_uint(value,width,*,reserved):
    return encode_uint(reserved.raw if value is None else value,width)
