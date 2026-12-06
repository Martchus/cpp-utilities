#include "../misc/flagenumclass.h"
#include "../misc/levenshtein.h"
#include "../misc/multiarray.h"

#ifdef CPP_UTILITIES_HAS_OPENSSL_CRYPTO
#include "../misc/signingkeys.h"
#include "../misc/verification.h"
#endif

// ML-DSA was added in OpenSSL 3.5
#if defined(CPP_UTILITIES_HAS_OPENSSL_CRYPTO) && OPENSSL_VERSION_NUMBER >= 0x30500000L
#define CPP_UTILITIES_HAS_OPENSSL_ML_DSA
#endif

#include "../conversion/stringbuilder.h"
#include "../conversion/stringconversion.h"

#include "../io/misc.h"

#include "../tests/testutils.h"

#include "resources/version.h"

#include <cppunit/TestFixture.h>
#include <cppunit/extensions/HelperMacros.h>

#include <regex>

using namespace std;
using namespace CppUtilities;
using namespace CppUtilities::Literals;
using namespace CPPUNIT_NS;

// test version check macro
#if CPP_UTILITIES_VERSION_CHECK(5, 2, 1) > CPP_UTILITIES_VERSION_CHECK(6, 0, 0)
#error "Check for major version doesn't work"
#endif
#if CPP_UTILITIES_VERSION_CHECK(5, 2, 2) > CPP_UTILITIES_VERSION_CHECK(5, 3, 0)
#error "Check for minor version doesn't work"
#endif
#if CPP_UTILITIES_VERSION_CHECK(5, 2, 1) > CPP_UTILITIES_VERSION_CHECK(5, 2, 2)
#error "Check for path version doesn't work"
#endif
#if CPP_UTILITIES_VERSION < CPP_UTILITIES_VERSION_CHECK(5, 0, 0)
#error "Library version seems wrongly defined, should be already >= 5.0.0"
#endif

/*!
 * \brief The MiscTests class tests misc functions and classes (mainly of files contained by the misc directory).
 */
class MiscTests : public TestFixture {
    CPPUNIT_TEST_SUITE(MiscTests);
    CPPUNIT_TEST(testMultiArray);
    CPPUNIT_TEST(testLevenshtein);
    CPPUNIT_TEST(testTestUtilities);
#ifdef CPP_UTILITIES_HAS_OPENSSL_CRYPTO
    CPPUNIT_TEST(testVerification);
#endif
#ifdef CPP_UTILITIES_HAS_OPENSSL_ML_DSA
    CPPUNIT_TEST(testVerificationMlDsa87);
#endif
    CPPUNIT_TEST_SUITE_END();

public:
    void setUp()
    {
    }
    void tearDown()
    {
    }

    void testMultiArray();
    void testLevenshtein();
    void testTestUtilities();
#ifdef CPP_UTILITIES_HAS_OPENSSL_CRYPTO
    void testVerification();
#endif
#ifdef CPP_UTILITIES_HAS_OPENSSL_ML_DSA
    void testVerificationMlDsa87();
#endif
};

CPPUNIT_TEST_SUITE_REGISTRATION(MiscTests);

void MiscTests::testMultiArray()
{
    static_assert(decltype(makeMultiArray<char>(3))::dimensionCount() == 1, "dimension count 1D");
    static_assert(decltype(makeMultiArray<char>(3, 2))::dimensionCount() == 2, "dimension count 2D");
    static_assert(decltype(makeMultiArray<char>(3, 2, 3))::dimensionCount() == 3, "dimension count 3D");

    auto array1d(makeMultiArray<char>(3));
    CPPUNIT_ASSERT_EQUAL(3_st, array1d.dimensionSize<0>());
    CPPUNIT_ASSERT_EQUAL(3_st, array1d.totalSize());
    array1d.at(0) = 'a';
    array1d.at(1) = 'b';
    array1d.at(2) = 'c';
    CPPUNIT_ASSERT_EQUAL("abc"s, string(array1d.data(), 3));

    auto array2d(makeMultiArray<char>(3, 2));
    CPPUNIT_ASSERT_EQUAL(3_st, array2d.dimensionSize<0>());
    CPPUNIT_ASSERT_EQUAL(2_st, array2d.dimensionSize<1>());
    CPPUNIT_ASSERT_EQUAL(6_st, array2d.totalSize());
    const char *const data(array2d.data());
    array2d.at(0, 0) = 'a';
    array2d.at(0, 1) = 'b';
    array2d.at(1, 0) = 'c';
    array2d.at(1, 1) = 'd';
    array2d.at(2, 0) = 'e';
    array2d.at(2, 1) = 'f';
    CPPUNIT_ASSERT_EQUAL("abcdef"s, string(data, 6));

    auto array3d(makeMultiArray<char>(3, 2, 3));
    CPPUNIT_ASSERT_EQUAL(3_st, array3d.dimensionSize<0>());
    CPPUNIT_ASSERT_EQUAL(2_st, array3d.dimensionSize<1>());
    CPPUNIT_ASSERT_EQUAL(3_st, array3d.dimensionSize<2>());
    CPPUNIT_ASSERT_EQUAL(18_st, array3d.totalSize());
    array3d.at(0, 0, 0) = 'a';
    array3d.at(0, 0, 1) = 'b';
    array3d.at(0, 0, 2) = 'c';
    array3d.at(0, 1, 0) = 'd';
    array3d.at(0, 1, 1) = 'e';
    array3d.at(0, 1, 2) = 'f';
    array3d.at(1, 0, 0) = 'g';
    array3d.at(1, 0, 1) = 'h';
    array3d.at(1, 0, 2) = 'i';
    array3d.at(1, 1, 0) = 'j';
    array3d.at(1, 1, 1) = 'k';
    array3d.at(1, 1, 2) = 'l';
    array3d.at(2, 0, 0) = 'm';
    array3d.at(2, 0, 1) = 'n';
    array3d.at(2, 0, 2) = 'o';
    array3d.at(2, 1, 0) = 'p';
    array3d.at(2, 1, 1) = 'q';
    array3d.at(2, 1, 2) = 'r';
    CPPUNIT_ASSERT_EQUAL("abcdefghijklmnopqr"s, string(array3d.data(), 18));

    auto stackMultiArray(makeFixedSizeMultiArray<char, 9>(3, 3));
    CPPUNIT_ASSERT_EQUAL(3_st, stackMultiArray.dimensionSize<0>());
    CPPUNIT_ASSERT_EQUAL(3_st, stackMultiArray.dimensionSize<1>());
    CPPUNIT_ASSERT_EQUAL(9_st, stackMultiArray.totalSize());
    stackMultiArray.at(0, 0) = 'a';
    stackMultiArray.at(0, 1) = 'b';
    stackMultiArray.at(0, 2) = 'c';
    stackMultiArray.at(1, 0) = 'd';
    stackMultiArray.at(1, 1) = 'e';
    stackMultiArray.at(1, 2) = 'f';
    stackMultiArray.at(2, 0) = 'g';
    stackMultiArray.at(2, 1) = 'h';
    stackMultiArray.at(2, 2) = 'i';
    CPPUNIT_ASSERT_EQUAL("abcdefghi"s, string(stackMultiArray.data(), 9));
}

void MiscTests::testLevenshtein()
{
    CPPUNIT_ASSERT_EQUAL(1_st, computeDamerauLevenshteinDistance("ab", "abc"));
    CPPUNIT_ASSERT_EQUAL(1_st, computeDamerauLevenshteinDistance("abc", "ab"));
    CPPUNIT_ASSERT_EQUAL(2_st, computeDamerauLevenshteinDistance("xzaby", "xbay"));
    CPPUNIT_ASSERT_EQUAL(0_st, computeDamerauLevenshteinDistance("", ""));
    CPPUNIT_ASSERT_EQUAL(1_st, computeDamerauLevenshteinDistance("ab", "ba"));
    CPPUNIT_ASSERT_EQUAL(1_st, computeDamerauLevenshteinDistance("xaby", "xbay"));
    CPPUNIT_ASSERT_EQUAL(0_st, computeDamerauLevenshteinDistance("abc", "abc"));
    CPPUNIT_ASSERT_EQUAL(1_st, computeDamerauLevenshteinDistance("ab", "abc"));
    CPPUNIT_ASSERT_EQUAL(2_st, computeDamerauLevenshteinDistance("ca", "abc"));
    CPPUNIT_ASSERT_EQUAL(4_st, computeDamerauLevenshteinDistance("", "abcd"));
    CPPUNIT_ASSERT_EQUAL(4_st, computeDamerauLevenshteinDistance("abcd", ""));
    CPPUNIT_ASSERT_EQUAL(3_st, computeDamerauLevenshteinDistance("abcd", "d"));
    CPPUNIT_ASSERT_EQUAL(2_st, computeDamerauLevenshteinDistance("abcd", "bc"));
    CPPUNIT_ASSERT_EQUAL(3_st, computeDamerauLevenshteinDistance("abcd", "a"));
    CPPUNIT_ASSERT_EQUAL(2_st, computeDamerauLevenshteinDistance("adb", "abc"));
    CPPUNIT_ASSERT_EQUAL(2_st, computeDamerauLevenshteinDistance("xxaxx", "xxäxx"));
    CPPUNIT_ASSERT_EQUAL(1_st, computeDamerauLevenshteinDistance("xxöxx", "xxäxx"));
    CPPUNIT_ASSERT_EQUAL(11_st, computeDamerauLevenshteinDistance("this is a long text", "this is too long for stack"));
}

/*!
 * \brief Tests helper from TestUtilities namespace which aren't used in other tests anyways.
 */
void MiscTests::testTestUtilities()
{
    const auto workingCopyPathForNestedTestFile = workingCopyPath("subdir/nested-testfile.txt");
    CPPUNIT_ASSERT_EQUAL_MESSAGE("creation of subdirectories in working dir", "some file\n"s, readFile(workingCopyPathForNestedTestFile));

    const auto workingCopyPathUnderDifferentNameForNestedTestFile = workingCopyPathAs("subdir/nested-testfile.txt", "subdir2/foo.txt");
    const auto splittedPath = splitString<vector<string>>(workingCopyPathUnderDifferentNameForNestedTestFile, "/", EmptyPartsTreat::Omit);
    CPPUNIT_ASSERT_GREATEREQUAL(2_st, splittedPath.size());
    CPPUNIT_ASSERT_EQUAL_MESSAGE("different subdir", "subdir2"s, splittedPath[splittedPath.size() - 2]);
    CPPUNIT_ASSERT_EQUAL_MESSAGE("different file name", "foo.txt"s, splittedPath[splittedPath.size() - 1]);
    CPPUNIT_ASSERT_EQUAL_MESSAGE(
        "creation of subdirectories in working dir", "some file\n"s, readFile(workingCopyPathUnderDifferentNameForNestedTestFile));

    stringstream ss;
    ss << asHexNumber(16);
    CPPUNIT_ASSERT_EQUAL_MESSAGE("printing hex numbers", "0x10"s, ss.str());

    TESTUTILS_ASSERT_LIKE("assert like works", ".*foo.*", "   foo   ");
}

#ifdef CPP_UTILITIES_HAS_OPENSSL_CRYPTO
void MiscTests::testVerification()
{
    const auto key = std::string_view(
        R"(-----BEGIN PUBLIC KEY-----
MIGbMBAGByqGSM49AgEGBSuBBAAjA4GGAAQAWJAn1E7ZE5Q6H69oaV5sqCIppJdg
4bXDan9dJv6GOg70/t7q2CvwcwUXhV4FvCZxCHo25+rWYINfqKU2Utul8koAx8tK
59ohfOzI63I+CC76GfX41uRGU0P5i6hS7o/hgBLiVXqT0FgS2BMfmnLMUvUjqnI2
YQM7C55/5BM5Vrblkow=
-----END PUBLIC KEY-----)");
    const auto signature = std::string_view(
        R"(-----BEGIN SIGNATURE-----
MIGIAkIB+LB01DduBFMVs7Ea2McD7/kXpP0XktDNR7WpVgkOn4+/ilR8b8lpO9dd
FGmxKj5UVr2GpcWX6I216PjaVL9tr5oCQgFMpvNjSgFQ/KFaE+0d+QCegr3V7Uz6
sWB0iGdPa+oXbRish7HoNCU/k0lD3ffXaf8ueC78Zme9NFO18Ol+NWXJDA==
-----END SIGNATURE-----)");

    auto message = std::string("test message");
    CPPUNIT_ASSERT_EQUAL_MESSAGE("valid message", std::string(), verifySignature(key, signature, message));

    message[5] = '?';
    CPPUNIT_ASSERT_EQUAL_MESSAGE("manipulate message", "incorrect signature"s, verifySignature(key, signature, message));
    CPPUNIT_ASSERT_EQUAL_MESSAGE("manipulate message", "incorrect signature"s, verifySignature(key, signature, message));

    CPPUNIT_ASSERT_EQUAL_MESSAGE(
        "verifySignature can be called with array of signatures", "incorrect signature"s, verifySignature(SigningKeys::openssl, signature, message));
    CPPUNIT_ASSERT_EQUAL_MESSAGE(
        "verifySignature can be called with empty vector", "no keys provided"s, verifySignature(std::vector<std::string_view>(), signature, message));
}
#endif

#ifdef CPP_UTILITIES_HAS_OPENSSL_ML_DSA
void MiscTests::testVerificationMlDsa87()
{
    const auto key = std::string_view(
        R"(-----BEGIN PUBLIC KEY-----
MIIKMjALBglghkgBZQMEAxMDggohAP26vd9Wz22YuAE9DdwCzIdkl5S1GFF2yKog
U7Yvyo/lTg/mgNu26rZF7EVQA24a74WqRZZ1RU6JD44wVuWU9Vk43UCwc8oYhpmr
JA0lCEm4wQMISveoIB38PLtsv7dksd41Z3nO237HaxjvplPzRf/3z3LPik5lrFng
BtzSNrfo3P6Pgp3XROJuFM6I0oewAVHxdhgVQYSkaiVRrVM2/h3QwBgpfuVLWVxv
h8cn5ah8X7wf82PS295iEmSN5/DbzapJzZGaso6Io6tJrbNHK3WtOWfu0VD+KjBu
pFTEsp7k5bvDlMc/eUHvPJmmOEcrMBMy2aaGek5qfx2NocuUc6UT0oY/hPqAbH7H
WK54QFgYm1S1lK+CjiM8YcmX5d+y/kHzYMcGq7OQTPJVhI7UvVT7CrE8Ba73wDUj
RONlsmVcDNypVE2ZnWuUQ0stoa4/MeGedHjkDSOqcTAkwQhc3V/9Xj9BH28Jv0Cr
39Bt6sx39lrOGok5w+hvn/H78km271NsXTU10K0hhvx+8m7mRWoLxC8Q45VU9rBp
lf1gs2I7ka7ukEf0gEv8Ibumftinklt8HqbbhIpN7V6X/CziZ6CqLhq3nENPBVxM
eaZvaja0medA1DVanHWDPPVaulO1gwmHvZxbQNlCwglkfug/GeIJE+oxqjMGQs40
RWD+nBayY+rFQX8VOl3YDsmQ8G/CJYu+FPj034cBRSTYXgiPkfBfzQ7CXO2Ky+m1
uockO+wszjyl7MT2CUuQUWHgsNtSr1uilbx/ydaNBVBjW1PFjhxOt6PyPRdXUIqR
5XWdIlw5GxpaNbBiYBKXvFAZ3QXRBLa+gQSF+G2nY6Tp/g5kcyvupAH2u1ddCRv4
uK1NkAD4cwm5Uqb/9ZAnTYHCyidndy153WOuFQgwD27m/4qzXLA5hC8g0CZ1eSEv
0+dEFK8yuPyEDqGRHMLv+J6peYk2SznTcN9qAwQM2GvpTAKg/m74c8DDJqXppEoi
fxJhR57gNCAWg9WOuRb1JSeqYSfMbYH3l9lORJl9Q+2A9yMLeFswALotDAmCVxRm
QtHRDhvuUamhE2TyExtXujRlx+hUEyWyXlHJii0+ctEQ5Q+4dDO/YS1qz2kDYYxx
qmWM4kLCw4g4iUEyN2DyW7ZdUj07Uawuhw9PponnHi956BTJjXJH9Sw/9TjKyiy4
HUGvIwehMplCUWY4sekVQ/TfpXp6xjcugM8978kM5+hJ6O2ZbLqLqvqKCLJR6pBg
mh7X0hIGk5M8fC5s+GycnktmeXrCzjVjln1BuYvDe1xakid/AzaJJhQh8YsWAayK
sBl9KkiVkt3FZhnhkAFUgF0hziSdkoCnEMtc42onP1Lv739DOwgdcqZfcZahE+7z
BwVB/+U8GgyhM9HVEYJvxqjJuoYM5bRNNLCPCZ7to7S+YY7FmlfcPyk4x0/UVCM7
ezZ6Ckf8invSW6yQiT+TnyqtYqAQi0QVpuzARMJmD3k3sTidJTCFmKUNGQaeYvWw
+r75m21kCBxyfayqQT04d3sJiha+HPacqvMl76xIKl2korkeAZAN6PSPJMcBA39F
X1h0sFEFmw/mZQo42u46m3/C+fNSs9B1wQHa7bNtLJgxE2X0pxAe1K611N+FfZWt
PlnIWO+Y+1J6IdokfNibjTQ5c7/OYCafUQ2xnt90O1nO0o72vC2iLZ9bSpeZ9XrW
wy1CZmsvH/JEFYIabOfTxws7UcxIcSbjg7cuCF2MlWUA3Y4l69cU2YoYi3XFhrBX
N7JBX7tWu/8MDcnunLZKV5oq6rSy8b1qAAhQrGXGkc51j+8yq6zc/BHx9RGDSFzR
57cYDrSltJ4arMdm3w8osjJE2SEBl8NVfm25piCyGtI9UK5U/HKenHR+cfY/StWl
EPG8Bw/kY21t+jxOT33GsRe/qt7Mik/U55GeOCQ00wA8/Rcu90ogUuWjSt6ZJsEz
yuFQR8sgx0lwhazFb8V3r4THyPIsC208Ed+PzWCvotSoqalD3aKAEO5uO5/tgScc
nK7ppx+o13WJ0+ac5N7XYv9UInq5yLcSz6jUvBjZGWdBLoh003bVkSCT65XoCPOl
Izb5Rp3trCSq3Yxfs10n+u+uNlWFakEEW+OdLZSeN0RGtEbJmMtttRTkuQgcHBHT
yyV6zfM0so1h0FxiUFGGqzPQlRHOG8G0znoLySAxO9MLUTyzVqrwLX7dkRzzBU7Z
kF1Mt+Kf2R3h07mT7+8l78C161n73cMNeq2hI6ONmDnBh1CR/LN0b3wmfOcvDn9a
D5sAWjle0Tee32SXVX9BPQyN8PCsklEmmxSjfqife3yEaDsx0sjKSfmUwrlEnjPV
EFBEtSkK76/kMZzY8y5G/6rEdjl9gqNMyda+IOoLph66mJOazmP0XJGy7rdtOWW9
RqbcWljtgum/toZeNiSHdd69ximDLPRMT2FCjJX8OOr+VkfZBSGxI4ZtXeG1l+Ro
f4lhGachx7JAVI6Orf6lM92oBpEhVZoqr7jwxqVQJp79TcOpAblBOJTssHJDQs5j
zzygvnBbM2HJwggiQ+tb+ZS4Xox3ODPit6FAuVGCdE1+23xLNNwiuI4zFDmTZIfV
GjY7p5XQgLRG/ssy/w0NB2RkMuX0HhNDvjBhbMBSb94VH6bif/mnOgZEbHW9NOqI
6ADSzyfrFaOmYTDZB3cxyVKmpvomtD0fhFoNkWsKnFbiUJzCw0ZVhZ0f4wFPm4jb
kcu9htm95CxfGM+yJLSwUHBnmbZ5osLnF8+/WlrEhCOV6rNsy5YJTqZ8mI3d+jTy
wq4ZvJRYJEZyWHwtkmKSFeuln4lbrZqrJlVaLNYm7AP7I44ycLb2RMlATRN/n+o0
KgLDC+gskOsRszr1TxQ+0qD1IJtXhXZ6cUBdVFU8O3fLpD7EbGKCLJIQmGd5ZrnN
MS48+RXj1SLN6jHSHExAA7D5oHSognweQVCMJZ2pmrzmpr7XoxgyxgVm5eObH3YV
AO4vcE3MGmuzJT47OFF0LnpOh8TdUd0qnL068q3zsVXQNUJ/JE+DnDULrcy/wrXv
d/7FA/s0qV1Lmo96uRWE63GuA0NAqC4WyPL2WcTsvBJDaxKG/Ae6kwmxvzr4a2kL
5nfBsl+lSJ862Mf1InUILTj8kxQr/ZMwSb6EHU9GLCuaF3fdxYPtU8Je5KQJNFYX
3ZMql9tSkn/gxt/OuY3AI915cGocizVs4Vf2XleAGP2mn14X+CQvVRDYpnm3WJpO
VdYJysiKQPNtWLEqgC9KU3xTGsk4KhzmpAXUuUzPuZWSJshC+KQB+pFFSUBw1OBu
3B0t4p0eDSjQKh96CguOSbM8uykGPMK24rmRaREVBIW0rcuErDXGkj6ZozuCZPaE
89BSj31fsIYTx2UichlV8DRHZgJW+4ij9ftzi5kfK5nMZUNM/lwNDepVoptgD8BN
03YBGh0EK2BZJTqo7kdSDCaabj/1TA==
-----END PUBLIC KEY-----)");
    const auto signature = std::string_view(
        R"(-----BEGIN SIGNATURE-----
/yZxyS/TcSqOnJRRH3FLudmeO2IksOLYYKrMzXsy02J5ZE2t5lD3463tD2Qjwy25
GvHQPXA02GZcc4Y6TuO1M4fsoaj0slhuYt8Z+zvGDeeIPkKY3rdz1Nih8KW4JElj
waeZ6As8HK8Y3/UjUiObtNje7fya2l2uDnzRmyvAoUO/hU/j39HLJzkCZkPJD7Yg
0MjEXSyPc0VC1M2WNAMuFCSwk/SEmpCtYgPokR2BTK9n0+6WHMaAk2Xyl/5dTQWy
Vhiqsju7uic+ZPh1gS6tsKdYT4K3f43rc0gza2eYNn0nPK4LtthZ7//kxGVRLbJw
j+e2R2rZdaq2AmYsW9DnbIA8Z6BkfjiyPb74Cgh2fJrpJOlKyBzve5aIeMf0YBtx
CfKif4LQxNeefIZyFmFvPu16CzzQNw7/1BxSzm/kC8JxbKt4/YUf/dHQlxdPcRWD
iUSw3V4yvVsarvMgM6jpI/PT16AieVPXuggX+Uk1bO8Zz/5ZiZ7G9WVcRPd0bCUp
VoUcntMq5cNfPSFx2+ViZnmIXCcl7/muMzb0QrvvvoNaW5iIcSwRsUGZa5wvKbUZ
8+7vcTmAZexQPlghP/9x4UJKdtR/IjhcIh4jGX1v9E1OsmvAAw+i9tIyr3Xcua+Q
/qnXad4VpiTr52TG/RHCf39ilfWCK+rndtbeXUaj84xiL3NetfO5lvXom83aQlgU
/bAKhGEPXOK3NqSOy184vHZAiVFwFypXRzYILYglTfruPHklSjO/RU9da93CSBis
4qSj3LJUo/8QuIOhL//0L/EpbrZ+3PWaGWd+NUgA58SKXdkQmQtr0Bgqx+20KSQ4
Xs4qH2Qc1lXOrZNSWGlSlIWffECxDLGuJTPPSoSj9ZSoHdu1rB4O5yT53n8X5eZB
Ng9oMq3KXAgQqhMov6VxH36OS6N0O571cEh9wLZlxysTpKhTAcCkGLzf+q/JnRS+
4Memqm6DlI3GEB1jGp/vgpXxQ3Irz20PULZALM+9fOGR7Vub01zbbnadhRBjHZxh
/x/tJQZHvQL2/PZauVsH9VQ9HratwtcRlAi+5DfBUlA1oQEsEd1SrLR2FUU5Jt6M
zcBBaOwjxh1ar7C+WE4letDZJGDoVaZ5byBMn4uH+zA50ex9iiEgTQyJ53pJyVef
FxRBHy5VOAPYPavNAVyv9/Y7QiWHs1Ytj+HKEiuII+5+PRq2KiNlFhKCxbemNVt3
ZclAn/+qadyXfmxSK4m65ORTUNTFuviRubdfy+Ro2C8k2PrGwRqEkJ7RF9Z7v2nC
CB20HmbLZ+LfLksGEstcnjF/t9QfZ9CQvPnmSfJXTDQp7M6vQWZKpj5gd0qbG/Zc
3yY5jgncc0NbHy+IRT4Xi0jdld+kgGClbAmHNpMjgqAceNB/NLMS7P4lXsunwG7y
EgNSBnDji/wFvtJLAirKbhpDJvrT4hE70k8PxkK9vZJDiaZv/oa5IABgdR8Xc2i9
fB7AYT7IKw6mCFjlO9aHWEp0ppX1FsNiHKjXg0FrZhCaZvejBcqRJARSAKiNdria
sdQ62La/bUM+ntjINHOrUqltnABldtn9t66c+HHxFsyfjgwRD0uYBIZdHeU88I3S
IaDnUirkME1+nTAY1xHxDV0oMca1rJO8inkFe41Dxpu38U9ioWY4s26FID0fE1Wq
PrxN9DA5MxbcLLqV/HujQXX+YAEVuIQmpzL/MdwMiJnERg62aspGCk44VrTtamm+
+VrlmQnevgUVCbgbozsWLJ6H1IL9NxMtCG9I6/o5kb9zpEGWrLwAoeaiDNU8GggG
US/+g61E+yG2tpJXu/mZDNODJMF2yl/xXcvtd52dcv+Sl0dXSqoIgV1F3K3wBh+G
Ym3Xa+bGAK2F0TvMvEA7eMFMJ9v/7harDu+Bm2tt9kt2vlND24AfzQALu1CPh+BN
D5Y7o9t1FKBJXhMSmwYsnMF9L4CkzqzMmUUVo0ewZv2CoyQeDAq7KjvAFLjA9PxQ
bB76srKxse59Mi5wtuP2W0bnBH5lCIWTnJ/kK7vwKyGcj6KQGX+b+dhv6iwi/Ds0
dQ/pDHPU9v4TaZuM40yWKRPIjSgHPkTgn4F37MU9cgD3fqipTwJCtHha3kIPVq8C
Y4SQ671+lKb2A9RSbAeRQYnMSHTnx4w/m3pDfMAlJKfxsrVoLloAkJ8uCH0qZMr8
LUCYzZaLFZwcA0Oqof/uAv3tVfYxijvyzeMiE55qU/6XR2HUU3+Rvxq4m/0ycE6n
BCt5qwZTkZ7MNZD1CEYOVBPJrE/OPNujRgAVns6k6lDIR2NqU9+BdTTWiQI0e/cJ
55whDhvA6ksEsEek9yXDb3IJvPYgRExwDmblc3SJwu9PHcNYoKt30f9itOnU3Fmx
Sk2NsIaKrRCsCwrlI0m0jdGPk+1GOujZ9v6+M9QYcGXPe0WkOkUKmNExnTdAuk8R
0tkJVk9X6aniLVGLuqUQMIKt3uzbjfPoAOs46UrSmAnijvdMcvE1uwPH1VcY9Coo
VE76IOtsxuH05TShFSOr46U9I12xsDCiJS0lwtdTrRXFd6hz6g8jQWXjhlkYj9di
XaTzbXxx8OgEgVtegDzZa5Qt46On4CG/wQTHW9NGyKjZPqnfmOISAs/MMJ7oSYlE
4VVzdlBYbuBAU8lMxUwQwR/b85NmwAnF/VYAsX22M7ZiS3AQkf5pd2VWTyAf3yDH
VWNiOlJ4rurB24/4ga+PTSa7GKh0U2ZX0vwXa8Mu2ImxfFFnmSV/vN5Nd0wUp+og
Xa9O6ACMZmofNkndd8KQQ1PWaVPbx7IOjWkVXP3qGxYdQStJGmP7XrGR4WSrQuCy
r20RZqx7wKmLUaCFPyQTjmoTB9vQuFfufTJK9pcSYhRxYJSdXQUKqJ0tt7UrXKZX
rrY/EfY2O7Pz2BiMIOLHGBrRSMQVK/18W1QCsaF7BdUj1slqwBOae78V8DUM5Dxn
fDXGAIYU2Sdzy8cv4Mw1+JCScHwIcAg0h21P8IkVewHi248BygSsi4m/7juefw9Z
3b0pCVhcsqTrOpHl9D6afZ47TsWXwhq+6RcJ7TXTFi4s3UZsGf7DN1txzXFA7JK7
kHzO3056qNpHbOUwLHC2aTODyoXgt+7RgbZW53QsHTR2efXu11ON569srJ/qYxjf
qvC8gXK1m637IAqn1H4UjMT9yLV2un3fBPOQ7X11zAf16przFlJDqiraJWAUI9Cl
9Bx0BWmioGQYsJS/eri8hGp+6mqG5rnA3spOh5BKXbxWZrXENUR2mJa7ZGO4eV9T
FHvGiwtChCwUPEzA40WYTYo+0xRGv/LMDD7bRTU0GTFEkQOwFoyA12mqz3oBHaHV
YFIxN3pauHF7BMwpyfSqUh2XmVcaMkSVUnTYazLSzsU6x+PlkpGRdTDiV8I/1VGB
FdTPKUYbZgGlcBqpVDg1VIQmGC/KbgvLtNuzatqXUXwysdcPEfgKZidvWMpmkT09
zStK+5Iklqkzb4M7EmlitciJ9V/kt5E+qqwM0ftxLes9dIyqk6ocxYZ8FDufmxDo
38PYuJsjZvlBJxeci9QmuDN0TvC8o2kaY3sLxB8D82muXQBmZrSNp85V70T3fhIZ
qEunw6XbOHeYiNyxqFoso1+8+pI/RKc6mQDMmQgkBbIfRU0G2r5OoWkfLuHVtLBe
PMqLS4ADKzBljK8sps02U8QNPIwk8h1LLlR/53EsUGt8nyGFMCEYJUoPZUD4bbW4
Fr23w3ysA7L7Z25NFQd47zqWKGxV8DuGfWeuBUZihqfCmn+xg5dJLfIwXpbuvibN
/ETPhi0mry1tcXVUaeRky9CIHEHQGtSwXJsWiNLEvUfYcrLHXNJlh5O7pyuLNIsc
M4x7nyKlUzZloj5+Zwty7d/6kC2VYNdlqJzAFYEDYHuJwjZetbGsRinKsuXlQ4o4
Rzm6vuwnCZxfVztTR9wok25fljKueloK0/2Us8rwFWh9+5EWjgdvjHtCcTIgFdRN
wMjNy2onUjAcvABX3VmbffI4anienuHPoe4vzOnLogpM4m+3ez1957CClleFkM4f
/Rfgqy7/nIBjphtc2DNaNM2pDPmK5gD5lW837hwppSil8hUlVdFKa+T+RSREWQYF
Caba1EImaRKeKRhxAQ82lBelcza8sUxhAcnF6Du9/QbfYucyktW7iGaR4ZeRMCJ+
z+te8NzwLbaz76LCW+OFYzzCjilRvcnPw/VnnNdPE22L6YzsV52Hhtx62JZ+Rdfv
s5lr1J/WfpImXqkZYqIgps2N11iNdfs8qrJZUY1nNTl8JCNPbhkt4457r3x37PBD
9f8nruzojhKvVWU3OvI3pt1s2tGnR2wHxxIsyr1fJ6lXjVqM2zmUpbwnK6CAgwAa
hWvOoH/mm/xkpSIOJNp7KDTX7y2K4zS/yU8yXctyrp+mhBSWLuwtImMYwT6/iSx4
LuYlu02xYOqokegw3hwMQwm6ZSMNGbJ2ARGlt5tnWLTKkzJWAKsn0y90yCVFhnhY
JyNvWtRIOUhEGttFbyLrrUrzzi/ljASP+w8dqTDxCpBbmc3hihHdVkq4UsApWWL3
GV8mVgHeDsUJx1HimcICx9tDUEfmgdqYXalbKMQeaLEClLrha4+KjjB65fo3M2j6
/7BV4m1K1kOpFpBysdwWDE+vaGwVrzwKzZRczmD6t0LqC3if/NX+A1Yx3VrlhK+q
aUxwWWq5Wlv9im2neWVrIXEy5tt41C2Yh/+MhgBR+UE6HcspzSRhYsOSoIrD4TbW
rWKYs27B9xCh1U/9ok5nH10VxUp1U9Rcqv+tl3Or8wIHpYVoZAJXfC38G0dStRvl
Dbh+Mo6ypMefS+rClLxtbHt58cmvqfjZEiaEoi8RnAZQTMEao8GabcjjBJyjjgr4
0GohbSYRmGxs8Qwf4dzb1ximocMiBMdqjFN9pRMNhCm7qBv0fZgzg4hqes1KG4uN
IpIr/ZxJpmTIiO+qcsssQPhjv8ODN/iccl6LQPGTv+Ru+AkxUupKc8T/vnhZ8LiK
vFFXbn0Nw+j5g8yahoLuEk2skytiwQWSl8iVyDoTVFNPRKLMJk98a2z0OhRhWy9q
rY2EilyudZhq+yudHF+ttYUcMeb3J6Rlu3J/rcP9XE39JNCTx8XhC4h4yS6cfq0x
Ds2CTyW4y3dvobGGkoBJ5kIHDWCydOjylrirnvKWL68IclNjafpH/T9b1kbo5n+1
ZvvyrBBFuFgq6xk/t/O2KF9CzTRmf6GySMgHXw5t+zw8p3OKZyZhQeP029jOym+m
Qtb6qYwYEuvH4iIB2aidD8DuqvIYZx9DhrzQTT0KMz4dKebdvMjAwtQ5IQtd8RPh
AQFuUtBmZ7SmDWEYAZ5Z6+K2jedHZQRPQcXfDh5gy1j6LyndYOi0EJTBowCu6ucM
R4g3znyp5uFZUuRVGHKR672v81GeRMj71dK9OYffCkKSczJL1g7YVnyWH05YgGeA
df74Va1L/h0Euo/BAaCNDLTk4ObuxQBdIT3wwlZuwWgLCcWe9QyQpmNqee1bqaIl
WAmORxCb7jjDVbKzoRPOPO22rEN4LDu5XEJ8A7HxmVUfbOg7s61FlQn89kjPX1Ej
MiaTXd1OwxWdaxjqVAoVhqjs9ZcA3hWjOAbuGSq+Ou2munLhxYWdSUvdi7d63O9U
FEFzKD+PKUBfz9raRKE6zS5E5TednnWBW2SWXSKX+IZaDL8SiJGrpJekr6DTP7Vf
ec+0LiTNhLymyRrkINfBhOIgYutsW0JRd+EmxGz32FMEHM9QsCW5mgsD+m6OUVZV
vXmYBXUJFOZrHwd9ZhKLoYkNpDg2kbiO3fpoZAGfeib/RqFQ9c3wxMdCfPSxn4k5
jiAuupyJ4kUcEQ7P85uzRI2bAKxFbikcdk5w4z9TcUJqFvvONMPpI0CDsvYKpmWs
0K2maMH9zUVPz+CnH1GrraCyLmouG/r2SsgE2VSPNJimz2XecgUlqqPW85MZYUv1
EW3iBGWA3fU5JdeBciSiCa1/i6upXF9dL5BHMQ8TqwKPy2D1PSiSzXIkWbX0h2yf
DOFYD142jGw+nZ60Jh+5W5QLdlV535bDjNCPGgo1PmWN3+cxw9HTR3uMr9HfChwg
IT9AXcPFDCdTXnUALTREWWqHKzJKo6q84iFRUlh+ocTl8vwAAAAAAAAAAAAAAAAA
AAAAAAAAAAAAAAADBw0WGyIpMw==
-----END SIGNATURE-----)");

    auto message = std::string("test message");
    CPPUNIT_ASSERT_EQUAL_MESSAGE("valid ML-DSA-87 message", std::string(), verifySignature(key, signature, message));

    message[5] = '?';
    CPPUNIT_ASSERT_EQUAL_MESSAGE("manipulate ML-DSA-87 message", "incorrect signature"s, verifySignature(key, signature, message));
}
#endif

// test flagenumclass.h

namespace FlagEnumTests {
enum class TestFlags { None, Foo = 1, Bar = 2, Baz = 4, Biz = 8 };
}

CPP_UTILITIES_MARK_FLAG_ENUM_CLASS(FlagEnumTests, FlagEnumTests::TestFlags);

namespace FlagEnumTests {

constexpr bool testFlagEnumClass()
{
    // test const operations
    const auto testFlags = TestFlags::Foo | TestFlags::Baz;
    static_assert((testFlags & TestFlags::Foo) == TestFlags::Foo);
    static_assert(testFlags && TestFlags::Foo);
    static_assert(!(testFlags && TestFlags::Bar));
    static_assert((testFlags & TestFlags::Bar) == TestFlags::None);
    static_assert(testFlags && TestFlags::Baz);
    static_assert((testFlags & TestFlags::Baz) == TestFlags::Baz);
    static_assert(checkFlagEnum(testFlags, TestFlags::Foo | TestFlags::Baz));
    static_assert(checkFlagEnum(testFlags, TestFlags::Foo));
    static_assert(!checkFlagEnum(testFlags, TestFlags::Foo | TestFlags::Bar));

    // test modifying
    auto nonConstFlags = TestFlags::Foo | TestFlags::Biz;
    modFlagEnum(nonConstFlags, TestFlags::Foo | TestFlags::Bar, false);
    nonConstFlags += TestFlags::Bar;
    modFlagEnum(nonConstFlags, TestFlags::Baz | TestFlags::Biz, true);
    return nonConstFlags == (TestFlags::Bar | TestFlags::Baz | TestFlags::Biz);
}
static_assert(testFlagEnumClass());

} // namespace FlagEnumTests
