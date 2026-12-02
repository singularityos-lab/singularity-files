namespace Singularity.Apps.Files {
    /**
     * Formats times of day the way the desktop clock does: 24-hour unless
     * the "clock-use-12h" key of dev.sinty.desktop is set.
     */
    public class TimeFormat : Object {
        private const string DESKTOP_SCHEMA = "dev.sinty.desktop";
        private const string KEY_12H = "clock-use-12h";

        private static TimeFormat? instance = null;
        private GLib.Settings? desktop = null;

        /** Emitted when the user switches between 12- and 24-hour time. */
        public signal void changed();

        public static unowned TimeFormat get_default() {
            if (instance == null) instance = new TimeFormat();
            return instance;
        }

        private TimeFormat() {
            // Files also runs outside the Singularity desktop, where the
            // schema (or the key, on an older desktop) may be missing.
            var source = GLib.SettingsSchemaSource.get_default();
            var schema = source != null ? source.lookup(DESKTOP_SCHEMA, true) : null;
            if (schema == null || !schema.has_key(KEY_12H)) return;
            desktop = new GLib.Settings(DESKTOP_SCHEMA);
            desktop.changed[KEY_12H].connect(() => changed());
        }

        public bool use_12h {
            get { return desktop != null && desktop.get_boolean(KEY_12H); }
        }

        /** Time of day of @when, in the user's clock format. */
        public static string time(DateTime when) {
            return format_time(when, get_default().use_12h);
        }

        /** @date_format applied to @when, followed by its time of day. */
        public static string date_time(DateTime when, string date_format) {
            return when.format(date_format) + time(when);
        }

        public static string format_time(DateTime when, bool use_12h) {
            // Plain %l pads single-digit hours with a figure space.
            return when.format(use_12h ? _("%-l:%M %p") : _("%H:%M"));
        }
    }
}
