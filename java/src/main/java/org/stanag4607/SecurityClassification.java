// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
public enum SecurityClassification {
  TOP_SECRET(1), SECRET(2), CONFIDENTIAL(3), RESTRICTED(4), UNCLASSIFIED(5);
  private final int wireValue;
  SecurityClassification(int wireValue){ this.wireValue=wireValue; }
  public int wireValue(){ return wireValue; }
  public static SecurityClassification fromWire(int value){
    for(var item: values()) if(item.wireValue==value) return item;
    return null;
  }
}
