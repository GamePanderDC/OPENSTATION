#include "assistant/assistant_intents.hpp"
#include <cassert>

int main() {
    using openstation::is_assistant_stop_request;
    assert(is_assistant_stop_request("выключись"));
    assert(is_assistant_stop_request("алиса, выключись!"));
    assert(is_assistant_stop_request("алиса, пожалуйста выключись."));
    assert(!is_assistant_stop_request("выключи телевизор"));
    assert(!is_assistant_stop_request("телевизор выключись"));
    assert(!is_assistant_stop_request("не выключись"));
    assert(!is_assistant_stop_request("выключи музыку"));
    assert(openstation::block_power_tool_for_stop(true, "tv_hdmi_cec"));
    assert(openstation::block_power_tool_for_stop(true, "device_power"));
    assert(openstation::block_power_tool_for_stop(true, "remote_control"));
    assert(!openstation::block_power_tool_for_stop(false, "tv_hdmi_cec"));
    assert(!openstation::block_power_tool_for_stop(true, "stop_assistant"));
    assert(openstation::normalize_device_power_action("restart_daemon") == "restart_daemon");
    assert(openstation::normalize_device_power_action("restart") == "restart_daemon");
    assert(openstation::normalize_device_power_action("reboot_daemon") == "restart_daemon");
    assert(openstation::normalize_device_power_action("wake") == "screen_wake");
    assert(openstation::normalize_device_power_action("sleep") == "screen_sleep");
    assert(openstation::normalize_device_power_action("reboot") == "reboot");
    assert(openstation::should_reject_timer_without_context("10", ""));
    assert(openstation::should_reject_timer_without_context("на 10", ""));
    assert(openstation::should_reject_timer_without_context("громкость на 10", ""));
    assert(!openstation::should_reject_timer_without_context("поставь таймер на 10 минут", ""));
    assert(!openstation::should_reject_timer_without_context("засеки 5 минут", ""));
    assert(!openstation::should_reject_timer_without_context("10 секунд", ""));
    assert(!openstation::should_reject_timer_without_context("10", "на сколько поставить таймер?"));
    assert(!openstation::should_reject_timer_without_context("", ""));
}
