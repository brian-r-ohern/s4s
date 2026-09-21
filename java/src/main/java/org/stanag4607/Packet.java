// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
import java.util.List;
public record Packet(PacketHeader header, List<Segment> segments, long offset, byte[] raw) {
  public Packet { segments=List.copyOf(segments); raw=raw.clone(); }
  @Override public byte[] raw(){return raw.clone();}
  public long endOffset(){return offset+header.packetSize();}
}
