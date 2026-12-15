//! Digamma's entry in the managed phone home screen. SPDX-License-Identifier: GPL-3.0-only
use super::{
    APP_YOUTUBE_ID, STOCK_PHONE_APP_IDS, YT_LABEL_HASH, YT_TILED_TEX_ID, is_readable_ptr,
};
use std::ffi::c_void;
use std::sync::OnceLock;

// On the supported x64 build each list item consists of exactly two words.
// In particular +0x38 is the data of the item THREE rows later, not a
// second candidate for this row. Never search for an icon in adjacent rows.
#[repr(C, align(16))]
pub(super) struct Tile {
    row_type: usize,
    data: Box<AppData>,
}

#[repr(C, align(16))]
struct AppData {
    data_type: usize,
    app_id: u32,
    label: u32,
    texture: u64,
    notification: u8,
    enabled: u8,
    reserved: [u8; 6],
}

const _: () = assert!(size_of::<Tile>() == 16 && size_of::<AppData>() == 32);

// Cache only type information and our own fields. Neither object holds a
// reference to a stock row or collection, so reordering the apps is harmless.
pub(super) static DIGAMMA: OnceLock<Tile> = OnceLock::new();

impl Tile {
    /// The caller supplies the current row during the list callback.
    pub(super) unsafe fn observe(cache: &OnceLock<Self>, row: *mut c_void) {
        if cache.get().is_some()
            || !row.cast::<usize>().is_aligned()
            || !is_readable_ptr(row as usize, size_of::<Self>())
        {
            return;
        }
        // SAFETY: the callback owns this row for the duration of the read.
        let [row_type, data] = unsafe { row.cast::<[usize; 2]>().read() };
        if row_type == 0
            || data % align_of::<usize>() != 0
            || !is_readable_ptr(data, size_of::<AppData>())
        {
            return;
        }
        // Read only the type and ID. Labels can be unset on first population.
        let data_type = unsafe { (data as *const usize).read() };
        let app_id = unsafe { (data as *const u32).add(2).read() };
        if data_type == 0 || !STOCK_PHONE_APP_IDS.contains(&app_id) {
            return;
        }
        cache.get_or_init(|| Self {
            row_type,
            data: Box::new(AppData {
                data_type,
                app_id: APP_YOUTUBE_ID,
                label: YT_LABEL_HASH,
                texture: YT_TILED_TEX_ID,
                notification: 0,
                enabled: 1,
                reserved: [0; 6],
            }),
        });
    }

    pub(super) fn row_type(&self) -> *mut c_void {
        self.row_type as *mut c_void
    }

    // The UI's callback takes an opaque pointer but only reads the binding.
    pub(super) fn as_row(&self) -> *mut c_void {
        std::ptr::from_ref(self).cast_mut().cast()
    }
}

// Item lookups and enumeration use the same immutable tile. Never ask the
// stock list for the extra index, even if it has not supplied a valid row yet.
pub(super) fn bind_extra(
    cache: &OnceLock<Tile>,
    index: u32,
    count: u32,
    bind: impl FnOnce(&Tile),
) -> bool {
    if index != count {
        return false;
    }
    if let Some(tile) = cache.get() {
        bind(tile);
    }
    true
}

#[derive(Debug, PartialEq, Eq)]
pub(super) enum HomeEvent {
    Focus,
    Launched,
    Pass,
}

// The slot number can change when the phone is reopened. Route only the
// Digamma app ID, and leave every other stock app's launch with the game.
pub(super) fn home_event(hash: u32, phone_open: bool) -> HomeEvent {
    use super::{
        is_hash, phone_screen, PhoneApp, FOCUSED_CUSTOM_APP, LAST_STOCK_APP_ID,
        HASH_EXIT_CASE, HASH_EXIT_LOWER, HASH_LAUNCH_CASE, HASH_LAUNCH_LOWER,
        HASH_TEMP_EXIT_CASE, HASH_TEMP_EXIT_LOWER,
    };
    use std::sync::atomic::Ordering;
    super::update_phone_open(phone_open);
    if !phone_open {
        return HomeEvent::Pass;
    }
    if hash == APP_YOUTUBE_ID {
        FOCUSED_CUSTOM_APP.store(PhoneApp::Digamma as u8, Ordering::Release);
        return HomeEvent::Focus;
    }
    // A launch is a single use of the current selection. Clear it on
    // cancellation, a new home screen, or a move to any other app, too.
    let focused = FOCUSED_CUSTOM_APP.swap(PhoneApp::None as u8, Ordering::AcqRel);
    if is_hash(hash, HASH_LAUNCH_LOWER, HASH_LAUNCH_CASE) {
        if focused == PhoneApp::Digamma as u8 {
            phone_screen::diag_log("Launching Digamma from the phone home screen");
            phone_screen::open_app(PhoneApp::Digamma);
            return HomeEvent::Launched;
        }
    } else if hash != 0
        && !is_hash(hash, HASH_EXIT_LOWER, HASH_EXIT_CASE)
        && !is_hash(hash, HASH_TEMP_EXIT_LOWER, HASH_TEMP_EXIT_CASE)
    {
        LAST_STOCK_APP_ID.store(hash, Ordering::Relaxed);
    }
    HomeEvent::Pass
}

#[cfg(test)]
mod tests {
    use super::*;
    use super::super::{
        HASH_LAUNCH_CASE, HASH_LAUNCH_LOWER, is_custom_icon_id, phone_screen, PhoneApp,
    };

    #[test]
    fn adjacent_news_cannot_override_the_real_tile() {
        // Rows have a two-word wrapper. The News data in row 6 lies three
        // wrappers after row 3. Seeing it must never switch row 3 to News.
        let mut messages = [0usize; 12];
        messages[0] = 0x1d16af7690;
        messages[1] = 0xde4c1007; // app id + zero label during population
        messages[2] = 0xcd6d915afe40b53a;
        messages[3] = 0x100;
        let mut other = messages;
        other[1] = 0x00945ad8;
        let mut news = messages;
        news[1] = 0x6eaf6b7d;
        news[2] = 0x7b83e24910c3369e;
        let mut rows = [[0usize; 2]; 13];
        let mt = 0x1d11110000usize;
        rows[0] = [mt, messages.as_ptr() as usize];
        rows[3] = [mt, other.as_ptr() as usize];
        rows[6] = [mt, news.as_ptr() as usize];

        let cache = OnceLock::new();
        assert_eq!(APP_YOUTUBE_ID, 0xb9b873aa);
        assert_eq!(HASH_LAUNCH_LOWER, 0xe15de0a1);
        // An unfamiliar stock row cannot become the template just because
        // the row three places over is News.
        unsafe { Tile::observe(&cache, rows[3].as_mut_ptr().cast()) };
        assert!(cache.get().is_none());
        for index in [0, 3, 6] {
            unsafe { Tile::observe(&cache, rows[index].as_mut_ptr().cast()) };
        }
        let tile = cache.get().unwrap();
        assert_eq!(tile.row_type() as usize, mt);
        assert_eq!(tile.data.data_type, messages[0]);
        assert_eq!(messages[1], 0xde4c1007);
        assert_eq!(other[1], 0x00945ad8);
        assert_eq!(news[1], 0x6eaf6b7d);
        // Reuse the original storage. Neither refresh may point back to it.
        rows.fill([0; 2]);
        messages.fill(0);
        other.fill(0);
        news.fill(0);
        phone_screen::open_app(PhoneApp::None);
        for count in [11, 10] {
            let mut custom_count = 0;
            for index in 0..=count {
                let handled = bind_extra(&cache, index, count, |item| {
                    custom_count += 1;
                    // Read the binding as the phone does, independent of Rust field access.
                    let row = item.as_row().cast::<usize>();
                    let data = unsafe { *row.add(1) as *const u32 };
                    let id = unsafe { *data.add(2) };
                    assert_eq!(id, APP_YOUTUBE_ID);
                    assert_eq!(unsafe { *data.add(3) }, YT_LABEL_HASH);
                    assert!(is_custom_icon_id(unsafe { *data.add(4).cast::<u64>() }));
                    assert_eq!(unsafe { *data.add(6) }, 0x100);
                    assert_eq!(home_event(id, true), HomeEvent::Focus);
                    let launch = if count == 11 {
                        HASH_LAUNCH_CASE
                    } else {
                        HASH_LAUNCH_LOWER
                    };
                    assert_eq!(home_event(launch, true), HomeEvent::Launched);
                    assert!(phone_screen::is_youtube_open());
                    phone_screen::open_app(PhoneApp::None);
                });
                assert_eq!(handled, index == count);
            }
            assert_eq!(custom_count, 1);
            for stock in [0x00945ad8, 0x6eaf6b7d, 0xde4c1007] {
                assert_eq!(home_event(stock, true), HomeEvent::Pass);
                assert_eq!(home_event(HASH_LAUNCH_LOWER, true), HomeEvent::Pass);
                assert!(!phone_screen::is_youtube_open());
            }
        }
        super::super::update_phone_open(false);
    }

    #[test]
    fn only_a_focused_tile_on_the_open_phone_can_launch() {
        use super::super::{HASH_EXIT_CASE, HASH_EXIT_LOWER, HASH_TEMP_EXIT_CASE, HASH_TEMP_EXIT_LOWER,
                           update_phone_open};
        phone_screen::open_app(PhoneApp::None);
        update_phone_open(false);
        for launch in [HASH_LAUNCH_CASE, HASH_LAUNCH_LOWER] {
            assert_eq!(home_event(APP_YOUTUBE_ID, false), HomeEvent::Pass);
            assert_eq!(home_event(launch, false), HomeEvent::Pass);
            // Even if the phone manager reports open throughout, that alone
            // must never activate Digamma or resurrect the previous selection.
            update_phone_open(true);
            assert_eq!(home_event(launch, true), HomeEvent::Pass);
            for cancel in [0, HASH_EXIT_CASE, HASH_EXIT_LOWER, HASH_TEMP_EXIT_CASE,
                           HASH_TEMP_EXIT_LOWER, 0xde4c1007] {
                assert_eq!(home_event(APP_YOUTUBE_ID, true), HomeEvent::Focus);
                assert!(!phone_screen::is_youtube_open());
                assert_eq!(home_event(cancel, true), HomeEvent::Pass);
                assert_eq!(home_event(launch, true), HomeEvent::Pass);
            }
            assert_eq!(home_event(APP_YOUTUBE_ID, true), HomeEvent::Focus);
            update_phone_open(false);
            assert_eq!(home_event(launch, true), HomeEvent::Pass);
            assert_eq!(home_event(APP_YOUTUBE_ID, true), HomeEvent::Focus);
            assert_eq!(home_event(launch, false), HomeEvent::Pass);
            assert!(!phone_screen::is_youtube_open());
            assert_eq!(home_event(APP_YOUTUBE_ID, true), HomeEvent::Focus);
            assert_eq!(home_event(launch, true), HomeEvent::Launched);
            assert!(phone_screen::splash_active());
            phone_screen::open_app(PhoneApp::None);
            assert_eq!(home_event(launch, true), HomeEvent::Pass);
            assert_eq!(home_event(APP_YOUTUBE_ID, true), HomeEvent::Focus);
            assert_eq!(home_event(launch, true), HomeEvent::Launched);
            update_phone_open(false);
            assert!(!phone_screen::is_youtube_open());
        }
    }

    #[test]
    fn no_stock_fallback_for_an_unpopulated_extra_row() {
        let cache = OnceLock::new();
        let mut row = [1usize, 0];
        unsafe { Tile::observe(&cache, row.as_mut_ptr().cast()) };
        assert!(bind_extra(&cache, 10, 10, |_| panic!("invalid tile")));
    }
}
