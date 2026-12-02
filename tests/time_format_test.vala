using Singularity.Apps.Files;

string schema_xml (string id, string key, string type, string value) {
    return """<schemalist><schema id="%s" path="/test/time-format/">
        <key name="%s" type="%s"><default>%s</default></key>
    </schema></schemalist>""".printf (id, key, type, value);
}

/** Compiles @xml into a schema source of its own; null if that cannot be done here. */
SettingsSchemaSource? compile (string xml) {
    try {
        string dir = DirUtils.make_tmp ("time-format-XXXXXX");
        FileUtils.set_contents (Path.build_filename (dir, "test.gschema.xml"), xml);
        int status;
        Process.spawn_sync (null, { "glib-compile-schemas", "--strict", dir }, null,
            SpawnFlags.SEARCH_PATH, null, null, null, out status);
        if (status != 0) return null;
        return new SettingsSchemaSource.from_directory (dir, null, false);
    } catch (Error e) {
        return null;
    }
}

void expect_24h (string xml) {
    var source = compile (xml);
    if (source == null) { Test.skip ("glib-compile-schemas unavailable"); return; }
    assert (!new TimeFormat (source).use_12h);
}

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

    // Everything short of a boolean key must leave times 24-hour.
    Test.add_func ("/time-format/fallback/no-schema-source", () => {
        assert (!new TimeFormat (null).use_12h);
    });
    Test.add_func ("/time-format/fallback/no-desktop-schema", () => {
        expect_24h (schema_xml ("org.example.other", "clock-use-12h", "b", "true"));
    });
    Test.add_func ("/time-format/fallback/no-key", () => {
        expect_24h (schema_xml ("dev.sinty.desktop", "other-key", "b", "true"));
    });
    Test.add_func ("/time-format/fallback/key-not-boolean", () => {
        expect_24h (schema_xml ("dev.sinty.desktop", "clock-use-12h", "s", "'yes'"));
    });
    Test.add_func ("/time-format/setting/follows-key", () => {
        var source = compile (schema_xml ("dev.sinty.desktop", "clock-use-12h", "b", "false"));
        if (source == null) { Test.skip ("glib-compile-schemas unavailable"); return; }
        var format = new TimeFormat (source);
        assert (!format.use_12h);
        var settings = new Settings.full (source.lookup ("dev.sinty.desktop", false), null, null);
        settings.set_boolean ("clock-use-12h", true);
        assert (format.use_12h);
        settings.set_boolean ("clock-use-12h", false);
        assert (!format.use_12h);
    });

    Test.run ();
}
