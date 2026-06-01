#include <unity.h>

long mapint(float x, long in_min, long in_max, long out_min, long out_max)
{
    if (in_max <= in_min) return out_min;
    return (long)((x - in_min) * (float)(out_max - out_min) / (float)(in_max - in_min) + out_min);
}

void test_mapint_zero_to_255(void)
{
    TEST_ASSERT_EQUAL_INT(0, mapint(0, 0, 999, 0, 255));
    TEST_ASSERT_EQUAL_INT(255, mapint(999, 0, 999, 0, 255));
}

void test_mapint_midpoint(void)
{
    TEST_ASSERT_EQUAL_INT(128, mapint(500, 0, 999, 0, 255));
}

void test_mapint_zero_range(void)
{
    TEST_ASSERT_EQUAL_INT(50, mapint(100, 0, 0, 50, 100));
}

void test_mapint_negative_output(void)
{
    TEST_ASSERT_EQUAL_INT(-128, mapint(0, 0, 255, -255, 0));
    TEST_ASSERT_EQUAL_INT(0, mapint(255, 0, 255, -255, 0));
}

void test_mapint_quarter(void)
{
    TEST_ASSERT_EQUAL_INT(64, mapint(250, 0, 999, 0, 255));
}

void test_mapint_full_scale(void)
{
    TEST_ASSERT_EQUAL_INT(999, mapint(999, 0, 999, 0, 999));
}

void setup(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_mapint_zero_to_255);
    RUN_TEST(test_mapint_midpoint);
    RUN_TEST(test_mapint_zero_range);
    RUN_TEST(test_mapint_negative_output);
    RUN_TEST(test_mapint_quarter);
    RUN_TEST(test_mapint_full_scale);
    UNITY_END();
}

void loop(void) {}
