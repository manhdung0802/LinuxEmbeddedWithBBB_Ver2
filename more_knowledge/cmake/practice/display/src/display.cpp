#include "display.h"
#include <gtk/gtk.h>
#include <iostream>
#include <string>

namespace {
    struct DashboardState {
        float temp;
        float pressure;
        bool alarm_on;
        GtkWidget *label_sensor;
        GtkWidget *label_alarm;
    };

    // Hàm cập nhật chữ hiển thị trên giao diện
    static void update_display_text(DashboardState *state) {
        std::string info = "Nhiet do hien tai : " + std::to_string(state->temp).substr(0, 5) + " *C\n" +
                           "Ap suat khi quyen : " + std::to_string(state->pressure).substr(0, 4) + " Bar";
        gtk_label_set_text(GTK_LABEL(state->label_sensor), info.c_str());
    }

    // Callback khi bấm nút "Đọc lại cảm biến"
    static void on_btn_read_clicked(GtkWidget* /*widget*/, gpointer user_data) {
        auto *state = static_cast<DashboardState*>(user_data);
        state->temp += 0.5f;
        state->pressure += 0.02f;
        std::cout << "  [UI Action] -> Nguoi dung BAM NUT 'Doc Lai': Nhiet do moi = " 
                  << state->temp << " *C, Ap suat = " << state->pressure << " Bar\n";
        update_display_text(state);
    }

    // Callback khi bấm nút "Bật / Tắt Cảnh Báo"
    static void on_btn_alarm_clicked(GtkWidget* /*widget*/, gpointer user_data) {
        auto *state = static_cast<DashboardState*>(user_data);
        state->alarm_on = !state->alarm_on;
        if (state->alarm_on) {
            std::cout << "  [UI Action] -> BAM NUT CANH BAO: [!] COI BAO DONG DANG KEU!\n";
            gtk_label_set_text(GTK_LABEL(state->label_alarm), "TRANG THAI: [CANH BAO NGUY HIEM]");
        } else {
            std::cout << "  [UI Action] -> BAM NUT CANH BAO: [v] He thong an toan tro lai.\n";
            gtk_label_set_text(GTK_LABEL(state->label_alarm), "TRANG THAI: Binh thuong");
        }
    }

    // Callback khi bấm nút "Đóng giao diện"
    static void on_btn_close_clicked(GtkWidget* /*widget*/, gpointer user_data) {
        auto *window = static_cast<GtkWidget*>(user_data);
        std::cout << "  [UI Action] -> Nguoi dung BAM NUT 'Dong Giao Dien'. Ket thuc UI.\n";
        gtk_window_close(GTK_WINDOW(window));
    }
}

namespace Display {
    void show_message(const std::string& msg) {
        std::cout << "  [Display Console] >>> " << msg << " <<<\n";
    }

    void render_dashboard(float temp, float pressure) {
        std::cout << "  [Display] Dang khoi tao cua so giao dien GTK GUI...\n";

        // Khởi tạo GTK (truyền tham số rỗng)
        int argc = 0;
        char **argv = nullptr;
        gtk_init(&argc, &argv);

        // 1. Tạo cửa sổ chính
        GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
        gtk_window_set_title(GTK_WINDOW(window), "IoT Sensor Gateway - OLED Dashboard");
        gtk_window_set_default_size(GTK_WINDOW(window), 420, 260);
        gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);
        gtk_container_set_border_width(GTK_CONTAINER(window), 15);

        // Bắt sự kiện tắt cửa sổ bằng dấu X
        g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

        // 2. Tạo bố cục Box dọc (Vertical Box)
        GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
        gtk_container_add(GTK_CONTAINER(window), vbox);

        // 3. Tiêu đề
        GtkWidget *label_title = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(label_title), "<b><big>BANG DIEU KHIEN CAM BIEN IOT</big></b>");
        gtk_box_pack_start(GTK_BOX(vbox), label_title, FALSE, FALSE, 5);

        // 4. Nhãn thông số cảm biến
        GtkWidget *label_sensor = gtk_label_new(NULL);
        gtk_box_pack_start(GTK_BOX(vbox), label_sensor, FALSE, FALSE, 5);

        // 5. Nhãn trạng thái cảnh báo
        GtkWidget *label_alarm = gtk_label_new("TRANG THAI: Binh thuong");
        gtk_box_pack_start(GTK_BOX(vbox), label_alarm, FALSE, FALSE, 5);

        // Khởi tạo state dữ liệu truyền cho callback
        DashboardState state{temp, pressure, false, label_sensor, label_alarm};
        update_display_text(&state);

        // Đường kẻ phân cách
        GtkWidget *separator = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
        gtk_box_pack_start(GTK_BOX(vbox), separator, FALSE, FALSE, 5);

        // 6. Box ngang chứa các nút bấm (Buttons)
        GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 5);

        // Nút 1: Đọc lại
        GtkWidget *btn_read = gtk_button_new_with_label("Doc Lai Du Lieu");
        g_signal_connect(btn_read, "clicked", G_CALLBACK(on_btn_read_clicked), &state);
        gtk_box_pack_start(GTK_BOX(hbox), btn_read, TRUE, TRUE, 0);

        // Nút 2: Bật/Tắt Cảnh Báo
        GtkWidget *btn_alarm = gtk_button_new_with_label("Bat/Tat Canh Bao");
        g_signal_connect(btn_alarm, "clicked", G_CALLBACK(on_btn_alarm_clicked), &state);
        gtk_box_pack_start(GTK_BOX(hbox), btn_alarm, TRUE, TRUE, 0);

        // Nút 3: Thoát
        GtkWidget *btn_close = gtk_button_new_with_label("Dong Giao Dien");
        g_signal_connect(btn_close, "clicked", G_CALLBACK(on_btn_close_clicked), window);
        gtk_box_pack_start(GTK_BOX(vbox), btn_close, FALSE, FALSE, 5);

        // Hiển thị toàn bộ widget và chạy vòng lặp sự kiện
        gtk_widget_show_all(window);
        std::cout << "  [Display] Cua so giao dien dang hien thi! Hay bam thu cac nut tren man hinh.\n";
        gtk_main();

        std::cout << "  [Display] Da dong cua so giao dien.\n";
    }
}
