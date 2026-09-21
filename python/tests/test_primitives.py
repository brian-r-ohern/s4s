# SPDX-License-Identifier: Apache-2.0
from decimal import Decimal
import pytest
from stanag4607.errors import FormatError, TruncatedDataError
from stanag4607.primitives import *

@pytest.mark.parametrize('width',[1,2,3,4,8])
def test_unsigned_round_trip(width):
    maximum=(1<<(width*8))-1
    for value in (0,1,maximum//2,maximum): assert decode_uint(encode_uint(value,width),width)==value

@pytest.mark.parametrize('width',[1,2,3,4,8])
def test_signed_round_trip(width):
    bits=width*8
    for value in (-(1<<(bits-1)),-1,0,1,(1<<(bits-1))-1): assert decode_int(encode_int(value,width),width)==value

def test_integer_errors():
    with pytest.raises(OverflowError): encode_uint(256,1)
    with pytest.raises(OverflowError): encode_int(128,1)
    with pytest.raises(TruncatedDataError): decode_uint(b'\x00',2)

def test_ascii():
    assert encode_ascii('US',4)==b'US  '
    assert decode_ascii(b'US  ',4)=='US'
    with pytest.raises(OverflowError): encode_ascii('TOOLONG',3)
    with pytest.raises(ValueError): encode_ascii('café',4)
    with pytest.raises(FormatError): decode_ascii(b'\xff',1)

def test_masks():
    mask=set_bit(0,5); assert get_bit(mask,5); assert not get_bit(mask,4)
    assert decode_mask(encode_mask(mask,8),8)==mask
    assert set_bit(mask,5,False)==0

def test_unsigned_angle():
    assert encode_unsigned_binary_angle(90.0,16)==16384
    assert decode_unsigned_binary_angle(16384,16)==90.0
    with pytest.raises(ValueError): encode_unsigned_binary_angle(360.0,16)

def test_signed_angle():
    assert encode_signed_binary_angle(-180.0,16)==-32768
    assert encode_signed_binary_angle(90.0,16)==16384
    assert decode_signed_binary_angle(-32768,16)==-180.0
    with pytest.raises(ValueError): encode_signed_binary_angle(180.0,16)

def test_scaled():
    assert decode_scaled_integer(123,'0.25')==Decimal('30.75')
    assert encode_scaled_integer(30.75,'0.25')==123

def test_reserved():
    r=ReservedValue(0xffff)
    assert decode_optional_uint(b'\xff\xff',2,reserved=r) is None
    assert encode_optional_uint(None,2,reserved=r)==b'\xff\xff'
