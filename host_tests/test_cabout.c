#include <string.h>
#include "hy/cabout.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

static void test_outcome_strings(void)
{
    TEST_ASSERT_EQUAL_STRING("", hy_cab_outcome_str(HY_CABOUT_NONE));
    TEST_ASSERT_EQUAL_STRING("chimed", hy_cab_outcome_str(HY_CABOUT_CHIMED));
    TEST_ASSERT_EQUAL_STRING("lit", hy_cab_outcome_str(HY_CABOUT_LIT));
    TEST_ASSERT_EQUAL_STRING("chimed_lit", hy_cab_outcome_str(HY_CABOUT_CHIMED_LIT));
    TEST_ASSERT_EQUAL_STRING("clock_invalid", hy_cab_outcome_str(HY_CABOUT_CLOCK_INVALID));
    TEST_ASSERT_EQUAL_STRING("not_due", hy_cab_outcome_str(HY_CABOUT_NOT_DUE));
    TEST_ASSERT_EQUAL_STRING("no_switch", hy_cab_outcome_str(HY_CABOUT_NO_SWITCH));
    TEST_ASSERT_EQUAL_STRING("cooldown", hy_cab_outcome_str(HY_CABOUT_COOLDOWN));
    TEST_ASSERT_EQUAL_STRING("screen_in_use", hy_cab_outcome_str(HY_CABOUT_SCREEN_IN_USE));
    TEST_ASSERT_EQUAL_STRING("silent_sound_off", hy_cab_outcome_str(HY_CABOUT_SILENT_SOUND_OFF));
    TEST_ASSERT_EQUAL_STRING("silent_dnd", hy_cab_outcome_str(HY_CABOUT_SILENT_DND));
    TEST_ASSERT_EQUAL_STRING("silent_quiet", hy_cab_outcome_str(HY_CABOUT_SILENT_QUIET));
    TEST_ASSERT_EQUAL_STRING("speaker_failed", hy_cab_outcome_str(HY_CABOUT_SPEAKER_FAILED));
    TEST_ASSERT_EQUAL_STRING("", hy_cab_outcome_str(HY_CABOUT_COUNT));
    TEST_ASSERT_EQUAL_STRING("", hy_cab_outcome_str((hy_cab_outcome_t)200));
    for (int i = 1; i < HY_CABOUT_COUNT; i++) {
        TEST_ASSERT_TRUE(strlen(hy_cab_outcome_str((hy_cab_outcome_t)i)) > 0);
        for (int j = i + 1; j < HY_CABOUT_COUNT; j++)
            TEST_ASSERT_NOT_EQUAL(0, strcmp(hy_cab_outcome_str((hy_cab_outcome_t)i), hy_cab_outcome_str((hy_cab_outcome_t)j)));
    }
    TEST_ASSERT_EQUAL_STRING("match", hy_cab_trigger_str(HY_CABTRIG_MATCH));
    TEST_ASSERT_EQUAL_STRING("movement", hy_cab_trigger_str(HY_CABTRIG_MOVEMENT));
    TEST_ASSERT_EQUAL_STRING("", hy_cab_trigger_str(HY_CABTRIG_NONE));
}

static void test_outcome_react(void)
{
    TEST_ASSERT_EQUAL(HY_CABOUT_NO_SWITCH, hy_cab_outcome_react(false, HY_CHIME_PLAYED, false));
    TEST_ASSERT_EQUAL(HY_CABOUT_CHIMED, hy_cab_outcome_react(true, HY_CHIME_PLAYED, false));
    TEST_ASSERT_EQUAL(HY_CABOUT_LIT, hy_cab_outcome_react(false, HY_CHIME_PLAYED, true));
    TEST_ASSERT_EQUAL(HY_CABOUT_CHIMED_LIT, hy_cab_outcome_react(true, HY_CHIME_PLAYED, true));
    /* chime only: the silent reasons show */
    TEST_ASSERT_EQUAL(HY_CABOUT_SILENT_SOUND_OFF, hy_cab_outcome_react(true, HY_CHIME_SOUND_OFF, false));
    TEST_ASSERT_EQUAL(HY_CABOUT_SILENT_DND, hy_cab_outcome_react(true, HY_CHIME_DND, false));
    TEST_ASSERT_EQUAL(HY_CABOUT_SILENT_QUIET, hy_cab_outcome_react(true, HY_CHIME_QUIET, false));
    TEST_ASSERT_EQUAL(HY_CABOUT_SPEAKER_FAILED, hy_cab_outcome_react(true, HY_CHIME_SPEAKER_FAILED, false));
    /* with the light on too, a chime that did not play still names its reason */
    TEST_ASSERT_EQUAL(HY_CABOUT_SILENT_SOUND_OFF, hy_cab_outcome_react(true, HY_CHIME_SOUND_OFF, true));
    TEST_ASSERT_EQUAL(HY_CABOUT_SILENT_DND, hy_cab_outcome_react(true, HY_CHIME_DND, true));
    TEST_ASSERT_EQUAL(HY_CABOUT_SILENT_QUIET, hy_cab_outcome_react(true, HY_CHIME_QUIET, true));
    TEST_ASSERT_EQUAL(HY_CABOUT_SPEAKER_FAILED, hy_cab_outcome_react(true, HY_CHIME_SPEAKER_FAILED, true));
    /* the chime result is ignored when the chime is off */
    TEST_ASSERT_EQUAL(HY_CABOUT_LIT, hy_cab_outcome_react(false, HY_CHIME_DND, true));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_outcome_strings);
    RUN_TEST(test_outcome_react);
    return UNITY_END();
}
