// SPDX-License-Identifier: Apache-2.0
package org.stanag4607;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
public final class Primitives {
 private Primitives(){}
 public static long decodeUnsigned(byte[] d){if(d.length<1||d.length>8)throw new IllegalArgumentException("width");long v=0;for(byte b:d)v=(v<<8)|(b&0xffL);return v;}
 public static long decodeSigned(byte[] d){long v=decodeUnsigned(d);int bits=d.length*8;if(bits<64&&(v&(1L<<(bits-1)))!=0)v|=(-1L)<<bits;return v;}
 public static byte[] encodeUnsigned(long v,int w){if(w<1||w>8)throw new IllegalArgumentException("width");if(w<8&&(v<0||v>=(1L<<(w*8))))throw new ArithmeticException("range");byte[]o=new byte[w];for(int i=0;i<w;i++)o[w-1-i]=(byte)(v>>(8*i));return o;}
 public static byte[] encodeSigned(long v,int w){if(w<1||w>8)throw new IllegalArgumentException("width");if(w<8){int bits=w*8;long lo=-(1L<<(bits-1)),hi=(1L<<(bits-1))-1;if(v<lo||v>hi)throw new ArithmeticException("range");}byte[]o=new byte[w];for(int i=0;i<w;i++)o[w-1-i]=(byte)(v>>(8*i));return o;}
 public static String decodeAscii(byte[]d){byte[]n=d.clone();for(int i=0;i<n.length;i++){if((n[i]&0x80)!=0)throw new IllegalArgumentException("ASCII");if(n[i]==0)n[i]=' ';}int e=n.length;while(e>0&&n[e-1]==' ')e--;return new String(Arrays.copyOf(n,e),StandardCharsets.US_ASCII);}
 public static byte[] encodeAscii(String v,int w){byte[]r=v.getBytes(StandardCharsets.US_ASCII);if(r.length>w)throw new ArithmeticException("length");byte[]o=new byte[w];Arrays.fill(o,(byte)' ');System.arraycopy(r,0,o,0,r.length);return o;}
 public static boolean getBit(long m,int b){if(b<0||b>=64)throw new IllegalArgumentException("bit");return(m&(1L<<b))!=0;}
 public static long setBit(long m,int b,boolean p){if(b<0||b>=64)throw new IllegalArgumentException("bit");long f=1L<<b;return p?m|f:m&~f;}
 public static double decodeUnsignedBinaryAngle(long r,int b){double s=Math.scalb(1.0,b);if(b<1||r<0||r>=s)throw new IllegalArgumentException();return r*360.0/s;}
 public static long encodeUnsignedBinaryAngle(double d,int b){if(b<1||b>62||d<0||d>=360)throw new IllegalArgumentException();long s=1L<<b;return Math.round(d*s/360.0)%s;}
 public static double decodeSignedBinaryAngle(long r,int b){if(b<2||b>63)throw new IllegalArgumentException();long s=1L<<(b-1);if(r< -s||r>s-1)throw new IllegalArgumentException();return r*180.0/s;}
 public static long encodeSignedBinaryAngle(double d,int b){if(b<2||b>63||d< -180||d>=180)throw new IllegalArgumentException();long s=1L<<(b-1);return Math.max(-s,Math.min(s-1,Math.round(d*s/180.0)));}
 public static double decodeScaledInteger(long r,double s){return r*s;}
 public static long encodeScaledInteger(double v,double s){if(s==0)throw new IllegalArgumentException();return Math.round(v/s);}
}
