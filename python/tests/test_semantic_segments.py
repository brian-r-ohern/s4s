# SPDX-License-Identifier: Apache-2.0
from stanag4607.segments import decode_job_definition,decode_hrr,decode_maritime_mode,decode_packet_security
from stanag4607.primitives import encode_uint,encode_int,encode_ascii

def test_legacy_job_from_public_sample():
    from stanag4607.reader import read_packets
    p=read_packets('test-data/4607/Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607')
    seg=next(s for x in p for s in x.segments if s.header.segment_type_value==5)
    j=decode_job_definition(seg.payload)
    assert j.job_id==1 and j.sensor_model=='NORMAL' and len(j.bounding_area)==4

def test_edb_job_minimal():
    m=sum(1<<b for b in range(17,32))
    b=bytearray(encode_uint(m,4));b+=encode_uint(7,4)+encode_uint(255,1)+encode_ascii('MODEL',6)+encode_uint(0,1)+encode_uint(1,1)
    for _ in range(4): b+=encode_int(0,4)+encode_uint(0,4)
    b+=encode_uint(1,1)+encode_uint(300,2)
    j=decode_job_definition(bytes(b),edition_b=True)
    assert j.existence_mask==m and j.job_id==7 and j.nominal_revisit_interval_ds==300

def test_packet_security():
    p=decode_packet_security(b'\x03UNCLASSIFIED')
    assert p.syntax==3 and p.text=='UNCLASSIFIED'

def test_maritime_minimal():
    m=sum(1<<b for b in (31,30,29,28,21,12))
    b=encode_uint(m,4)+encode_uint(1,2)+encode_uint(2,2)+encode_uint(3,2)+encode_uint(1234,4)+encode_uint(1,1)+encode_uint(0,1)
    x=decode_maritime_mode(b)
    assert x.revisit_index==1 and x.mti_report_index==3 and x.crv_screening_enabled is True

def test_hrr_minimal_no_scatterers():
    bits=(39,38,37,34,33,31,30,29,28,27,25,24,23,22,18,17,16,15)
    m=sum(1<<b for b in bits)
    b=bytearray(encode_uint(m,5));b+=encode_uint(1,2)+encode_uint(2,2)+encode_uint(1,1)+encode_uint(0,2)+encode_uint(1,2)
    b+=encode_uint(0,1)+encode_uint(128,2)+encode_uint(128,2)+encode_uint(0,4)+encode_uint(0,4)
    b+=encode_uint(0,1)+encode_uint(0,1)+encode_uint(0,1)+encode_uint(0,2)+encode_uint(1,1)+encode_uint(0,1)+encode_uint(1,1)+encode_uint(0,1)
    h=decode_hrr(bytes(b))
    assert h.revisit_index==1 and h.number_range_samples==0 and h.magnitude_bytes==1 and not h.scatterers

def test_mission_and_free_text_from_public_sample():
    from stanag4607.reader import read_packets
    from stanag4607.segments import decode_mission, decode_free_text
    packets=read_packets('test-data/4607/Ed_1_pr_scenario_10tgts_precisionTargetingMask.4607')
    mission=next(s for p in packets for s in p.segments if s.header.segment_type_value==1)
    m=decode_mission(mission.payload)
    assert m.platform_configuration=='Test M' and m.reference_year==2010
    free=next(s for p in packets for s in p.segments if s.header.segment_type_value==6)
    f=decode_free_text(free.payload)
    assert f.originator_id=='Test Data' and f.recipient_id=='Test Data'

def test_legacy_hrr_uses_two_byte_target_scatterer_count():
    from stanag4607.segments import decode_hrr
    bits=(39,38,37,35,34,33,31,30,29,28,27,25,24,23,22,18,17,16,15)
    m=sum(1<<b for b in bits)
    b=bytearray(encode_uint(m,5)); b+=encode_uint(1,2)+encode_uint(2,2)+encode_uint(1,1)
    b+=encode_uint(0,2)+encode_uint(0,2)+encode_uint(1,2)
    b+=encode_uint(0,1)+encode_uint(128,2)+encode_uint(128,2)+encode_uint(0,4)+encode_uint(0,4)
    b+=encode_uint(0,1)+encode_uint(0,1)+encode_uint(0,1)+encode_uint(0,2)+encode_uint(1,1)+encode_uint(0,1)+encode_uint(1,1)+encode_uint(0,1)
    h=decode_hrr(bytes(b),edition_b=False)
    assert h.number_target_scatterers==0 and h.number_range_samples==0
