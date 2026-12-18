# libSceIcu

## add Functional

- [PatternProps](../../../core/libs/prx/libSceIcu/PatternProps.cpp) has no PS5 ABI or behavior measurements. The three scalar classifiers and four counted UTF-16 exports use [ICU 78.1's immutable properties](https://github.com/unicode-org/icu/blob/049e0d6a420629ac7db77256987d083a563287b5/icu4c/source/common/patternprops.cpp) and the [ICU 68.2 signatures](https://github.com/unicode-org/icu/blob/84e1f26ea77152936e70d53178a816dbfbf69989/icu4c/source/common/patternprops.h). An unreadable unit reached by a scan or an inaccessible length when read or updated faults. The UnicodeString overload of skipWhiteSpace still throws.
