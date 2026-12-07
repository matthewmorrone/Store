/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "appstore_refresh_coordinator.hpp"

#include <utility>

namespace appstore_ui {

AppStoreRefreshCoordinator::AppStoreRefreshCoordinator(Dependencies dependencies)
    : dependencies_(std::move(dependencies))
{
}

void AppStoreRefreshCoordinator::render_if(bool changed)
{
    if (changed && dependencies_.render) dependencies_.render();
}

RefreshPollResult AppStoreRefreshCoordinator::poll(uint32_t now)
{
    RefreshPollResult result;
    if (dependencies_.tick_battery) dependencies_.tick_battery(now);
    if (dependencies_.poll_region_debounce)
        result.region_debounce = dependencies_.poll_region_debounce(now);
    if (dependencies_.poll_registry_refresh)
        result.registry_refresh = dependencies_.poll_registry_refresh();
    if (dependencies_.poll_registry_operation)
        result.registry_operation = dependencies_.poll_registry_operation();
    if (dependencies_.poll_plan) result.plan = dependencies_.poll_plan();
    if (dependencies_.poll_summary) result.summary = dependencies_.poll_summary();
    if (dependencies_.status_expired)
        result.status_timeout = dependencies_.status_expired(now);
    if (dependencies_.top_status_due)
        result.top_status = dependencies_.top_status_due(now);
    if (dependencies_.hide_screenshot_overlay)
        result.screenshot_overlay = dependencies_.hide_screenshot_overlay(now);
    render_if(result.any());
    return result;
}

} // namespace appstore_ui
