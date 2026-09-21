# Step 3: Typed Packet Header

The common 32-byte Packet Header is decoded into immutable typed objects in Python, C++20, and Java 17. Every P1-P10 field is exposed, and the exact original 32 bytes are retained.

## Preservation policy

Unknown classification and exercise-indicator values are not rejected. Their numeric wire values remain available, which permits inspection of later editions or producer extensions without losing data. All security-code bits are retained even when a symbolic bit name has not yet been assigned.

## Compatibility

Python retains `security_system` as an alias for the corrected `security_classification_system` name. Java provides the same alias method.
