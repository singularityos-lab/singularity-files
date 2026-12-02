using Singularity.Apps.Files;

void main (string[] args) {
    Test.init (ref args);
    Intl.setlocale (LocaleCategory.ALL, "C");

    Test.add_func ("/time-format/24h", () => {
        assert (TimeFormat.format_time (new DateTime.local (2026, 3, 7, 15, 5, 0), false) == "15:05");
        assert (TimeFormat.format_time (new DateTime.local (2026, 3, 7, 0, 30, 0), false) == "00:30");
    });
    Test.add_func ("/time-format/12h", () => {
        assert (TimeFormat.format_time (new DateTime.local (2026, 3, 7, 15, 5, 0), true) == "3:05 PM");
        assert (TimeFormat.format_time (new DateTime.local (2026, 3, 7, 0, 30, 0), true) == "12:30 AM");
        assert (TimeFormat.format_time (new DateTime.local (2026, 3, 7, 11, 59, 0), true) == "11:59 AM");
    });

    Test.run ();
}
