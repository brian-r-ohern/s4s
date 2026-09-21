// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
public record Segment(SegmentHeader header, byte[] payload, long offset, byte[] raw) {
  public Segment { payload=payload.clone(); raw=raw.clone(); }
  @Override public byte[] payload(){return payload.clone();}
  @Override public byte[] raw(){return raw.clone();}
  public long endOffset(){return offset+header.segmentSize();}
}
