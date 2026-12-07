/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "appstore_presenter.hpp"

#include "appstore_fonts.hpp"
#include "appstore_paths.hpp"
#include "appstore_shortcut_bar.hpp"

#include <cctype>

namespace appstore_ui {
namespace {

constexpr uint32_t kStatusVisibleMs = 6000;

lv_obj_t *label(lv_obj_t *parent, const std::string &text, int x, int y, int w, int h,
                const lv_font_t *font, uint32_t color,
                lv_label_long_mode_t mode = LV_LABEL_LONG_CLIP)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_text_font(obj, font_for_text(text, font), 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    lv_obj_set_style_text_letter_space(obj, 0, 0);
    lv_label_set_long_mode(obj, mode);
    lv_label_set_text(obj, text.c_str());
    if (mode == LV_LABEL_LONG_SCROLL_CIRCULAR)
        lv_obj_set_style_anim_duration(obj, 4000, LV_PART_MAIN | LV_STATE_DEFAULT);
    return obj;
}

void strong_label(lv_obj_t *parent, const std::string &text, int x, int y, int w, int h,
                  const lv_font_t *font, uint32_t color,
                  lv_label_long_mode_t mode = LV_LABEL_LONG_DOT)
{
    label(parent, text, x, y, w, h, font, color, mode);
    label(parent, text, x + 1, y, w, h, font, color, mode);
}

void center_strong_label(lv_obj_t *parent, const std::string &text, int x, int y,
                         int w, int h, const lv_font_t *font, uint32_t color,
                         lv_label_long_mode_t mode = LV_LABEL_LONG_CLIP)
{
    lv_obj_t *first = label(parent, text, x, y, w, h, font, color, mode);
    lv_obj_set_style_text_align(first, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_t *second = label(parent, text, x + 1, y, w, h, font, color, mode);
    lv_obj_set_style_text_align(second, LV_TEXT_ALIGN_CENTER, 0);
}

void box(lv_obj_t *root, int x, int y, int w, int h, uint32_t color,
         uint32_t border, int border_width, int radius)
{
    lv_obj_t *obj = lv_obj_create(root);
    lv_obj_remove_style_all(obj);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_radius(obj, radius, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(obj, border_width, 0);
    lv_obj_set_style_border_color(obj, lv_color_hex(border), 0);
}

std::string app_initial(const appstore::StoreApp &app)
{
    for (char ch : app.name) {
        const unsigned char value = static_cast<unsigned char>(ch);
        if (std::isalnum(value))
            return std::string(1, static_cast<char>(std::toupper(value)));
    }
    return "A";
}

} // namespace

AppStorePresenter::AppStorePresenter(
    AppStoreSessionState &session, CatalogController &catalog,
    AppStoreViewModelFactory &view_models,
    InitializationProgressPage &initialization_page,
    CatalogDisplayPage &catalog_page, AppDetailPage &detail_page,
    StoreSettingsPage &settings_page, AppStoreImageRenderer &images,
    std::function<void()> draw_system_bar)
    : session_(session), catalog_(catalog), view_models_(view_models),
      initialization_page_(initialization_page), catalog_page_(catalog_page),
      detail_page_(detail_page), settings_page_(settings_page), images_(images),
      draw_system_bar_(std::move(draw_system_bar))
{
}

PageRenderContext AppStorePresenter::context(AppStoreUiPage &page)
{
    return {[this, &page]() { prepare(page); }, draw_system_bar_,
            [](const std::string &text, const lv_font_t *font) {
                return font_for_text(text, font);
            }};
}

void AppStorePresenter::prepare(AppStoreUiPage &page)
{
    page.clear_content();
    lv_obj_t *root = page.screen();
    rendered_root_ = root;
    images_.begin_frame();
    lv_obj_set_style_bg_color(root, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);
}

void AppStorePresenter::draw_category_selector(lv_obj_t *root)
{
    if (!images_.draw_packaged(root, "store_arrow_left.png", 14, 27))
        strong_label(root, "<", 14, 24, 14, 18, store_font("", 20), 0xFF6A3D);
    const std::string category = appstore::upper_ascii(session_.catalog.current_category_name());
    lv_obj_t *name = label(root, category, 28, 24, 204, 20,
                          store_font(category, 14, true), 0xFFFFFF,
                          LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(name, LV_TEXT_ALIGN_CENTER, 0);
    if (!images_.draw_packaged(root, "store_arrow_right.png", 238, 27))
        strong_label(root, ">", 238, 24, 14, 18, store_font("", 20), 0xFF6A3D);
}

void AppStorePresenter::draw_catalog_list(lv_obj_t *root)
{
    const auto &visible = session_.catalog.visible();
    const auto &apps = session_.catalog.apps();
    const int selected = session_.catalog.selected_index();
    const std::string category = session_.catalog.current_category_name();
    const bool show_categories = category == "All" || category == "Recommended";
    constexpr int rows = 4;
    const int first = (selected / rows) * rows;
    int y = 46;
    for (int row = 0; row < rows && first + row < static_cast<int>(visible.size()); ++row) {
        const auto &app = apps[visible[first + row]];
        const bool focused = first + row == selected;
        const bool expanded = focused && !app.description.empty();
        const int row_height = expanded ? 34 : 18;
        const int icon_size = expanded ? 28 : 16;
        const int icon_y = y + (expanded ? 3 : 1);
        const int icon_end = expanded ? 48 : 42;
        const bool flagged = !app.package_flag.empty();
        const int name_x = icon_end + (app.installed ? 14 : 0) + (flagged ? 14 : 0);
        if (focused) box(root, 8, y, 304, row_height,
                         app.installed ? 0x123C2A : 0x17434B,
                         app.installed ? 0x62D892 : 0x45BCC7, 1, 4);
        if (app.installed) {
            static const lv_point_precise_t points[] = {{0, 5}, {3, 8}, {10, 0}};
            lv_obj_t *check = lv_line_create(root);
            lv_obj_remove_style_all(check);
            lv_line_set_points(check, points, 3);
            lv_obj_set_pos(check, icon_end, y + 4);
            lv_obj_set_style_line_color(check, lv_color_hex(0x82E6A1), 0);
            lv_obj_set_style_line_width(check, 2, 0);
            lv_obj_set_style_line_rounded(check, true, 0);
        }
        if (flagged) {
            const auto color = app.package_flag == "Download failed" ? 0xFF8A85 : 0xFFD178;
            strong_label(root, "!", name_x - 13, y + 1, 12, 17, &lv_font_montserrat_12, color);
        }
        if (!images_.draw_app_icon(root, session_.app_dir, app, 12, icon_y, icon_size)) {
            box(root, 12, icon_y, icon_size, icon_size, 0x253840, 0x253840, 0, 4);
            center_strong_label(root, app_initial(app), 12, icon_y + 1, icon_size, 16,
                                &lv_font_montserrat_12, 0xFFFFFF);
        }
        int name_width = 304 - name_x;
        if (show_categories && !app.category.empty()) {
            const lv_font_t *font = store_font(app.category, 10);
            lv_obj_t *category_label = label(root, app.category, 200, y + (expanded ? 4 : 2), 104, 14,
                                             font, focused ? 0xB5DDE3 : 0x8FAAAF,
                                             LV_LABEL_LONG_DOT);
            lv_obj_set_width(category_label, LV_SIZE_CONTENT);
            lv_obj_update_layout(category_label);
            const int width = std::min(104, static_cast<int>(lv_obj_get_width(category_label)) + 4);
            name_width -= width + 8;
            lv_obj_set_width(category_label, width);
            lv_obj_set_x(category_label, 304 - width);
            lv_obj_set_style_text_align(category_label, LV_TEXT_ALIGN_RIGHT, 0);
        }
        label(root, app.name, name_x, y + 1, name_width, 18,
              store_font(app.name, focused ? 14 : 12, focused),
              app.installed ? (focused ? 0xB5F4C9 : 0x82D99C) : (focused ? 0xFFFFFF : 0xD5E1E5),
              LV_LABEL_LONG_DOT);
        if (expanded) catalog_page_.render_row_description(root, app, name_x, y + 20, 304 - name_x);
        y += row_height;
    }
}

bool AppStorePresenter::draw_detail_background(lv_obj_t *root,
                                                const appstore::StoreApp &app)
{
    const auto screenshots = detail_screenshot_paths(session_.app_dir, app);
    session_.detail_media.normalize_images(app.id, static_cast<int>(screenshots.size()));
    return !screenshots.empty() &&
           images_.draw_screenshot(root, screenshots[session_.detail_media.image_index()]);
}

void AppStorePresenter::render(Screen screen, bool registry_operation_running)
{
    rendered_root_ = nullptr;
    switch (screen) {
        case Screen::StartupSync:
            initialization_page_.render(context(initialization_page_), view_models_.initialization());
            break;
        case Screen::Home: {
            lv_obj_t *root = catalog_page_.screen();
            catalog_page_.render(
                context(catalog_page_), view_models_.catalog(lv_tick_get(), kStatusVisibleMs),
                [this, root]() { draw_category_selector(root); },
                [this, root]() { draw_catalog_list(root); },
                [this, root]() {
                    AppStoreShortcutBar::render_catalog(
                        root, session_.catalog.selected_app());
                });
            break;
        }
        case Screen::Detail: {
            appstore::StoreApp *selected = catalog_.ensure_selected();
            const auto screenshots = selected ? detail_screenshot_paths(session_.app_dir, *selected)
                                              : std::vector<std::string>{};
            detail_page_.render(
                context(detail_page_),
                view_models_.detail(selected, lv_tick_get(), kStatusVisibleMs),
                session_.detail_media, screenshots,
                [this](lv_obj_t *parent, const std::string &path, int x, int y) {
                    return images_.draw_thumbnail(parent, path, x, y);
                },
                [this](lv_obj_t *parent, const std::string &name, int x, int y) {
                    return images_.draw_packaged(parent, name, x, y);
                },
                [this](const appstore::StoreApp &app) {
                    AppStoreShortcutBar::render_detail(
                        detail_page_.screen(), session_.app_dir, app);
                });
            break;
        }
        case Screen::Confirm:
            detail_page_.render_confirmation(context(detail_page_), view_models_.confirmation());
            break;
        case Screen::Progress:
            detail_page_.render_progress(context(detail_page_), view_models_.progress(lv_tick_get()));
            break;
        case Screen::ErrorDialog:
            detail_page_.render_error(context(detail_page_), view_models_.error());
            break;
        case Screen::Registry: {
            const StoreSettingsViewModel model =
                view_models_.settings(registry_operation_running);
            settings_page_.render(context(settings_page_), model);
            AppStoreShortcutBar::render_settings(
                settings_page_.screen(), model.has_entry,
                model.has_entry && model.entry.builtin,
                !model.loading && !model.operation_running &&
                    !model.region_commit_pending);
            break;
        }
        case Screen::RegistryEdit:
            settings_page_.render_editor(context(settings_page_), view_models_.registry_editor());
            break;
        case Screen::ShareCode:
            catalog_page_.render_text_entry(context(catalog_page_), view_models_.share_code());
            break;
        case Screen::Search: {
            const SearchPageViewModel model = view_models_.search();
            catalog_page_.render_search(context(catalog_page_), model);
            break;
        }
        case Screen::Screenshots: {
            appstore::StoreApp *app = catalog_.ensure_selected();
            std::vector<std::string> screenshots;
            if (app) {
                screenshots = detail_screenshot_paths(session_.app_dir, *app);
                session_.detail_media.normalize_images(app->id,
                                                       static_cast<int>(screenshots.size()));
            }
            session_.detail_media.hide_overlay_if_elapsed(lv_tick_get(), 2000);
            ScreenshotOverlayViewModel model;
            model.has_app = app != nullptr;
            model.has_screenshots = !screenshots.empty();
            model.overlay_visible = session_.detail_media.overlay_visible();
            model.image_index = session_.detail_media.image_index();
            model.image_count = static_cast<int>(screenshots.size());
            model.loading = session_.detail_media.loading();
            model.load_failed = session_.detail_media.load_failed();
            detail_page_.render_screenshot_overlay(
                context(detail_page_), model,
                [this, app]() { if (app) draw_detail_background(detail_page_.screen(), *app); });
            break;
        }
    }
    if (session_.exit_hint_visible && rendered_root_) render_exit_hint(rendered_root_);
}

} // namespace appstore_ui
