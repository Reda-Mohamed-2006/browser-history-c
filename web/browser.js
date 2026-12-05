// بديل لملف Emscripten: بيكلم سيرفر بايثون المحلي اللي بيشغل history.dll
// نفس اسم الدالة createBrowserModule و ccall عشان script.js يشتغل من غير تعديل
function createBrowserModule() {

    // آخر حالة وصلت من السيرفر (بنقرا منها بدل ما نطلب كل مرة)
    let state = {
        current: "", index: -1, count: 0, history: [],
        canBack: false, canForward: false,
        backStack: [], forwardStack: [],
        bookmarks: [], bookmarkCount: 0
    };

    let message = "";

    // طلب متزامن للسيرفر، وبعد كل طلب بنحدّث الحالة
    function call(path, params) {
        const q = params ? "?" + new URLSearchParams(params).toString() : "";
        const xhr = new XMLHttpRequest();
        xhr.open("GET", "/api/" + path + q, false);
        xhr.send();
        try {
            state = JSON.parse(xhr.responseText);
        } catch (e) {
            message = "Server is not running";
            return state;
        }
        message = state.error || state.message || "";
        return state;
    }

    const handlers = {
        browser_init:          () => { call("state"); return null; },
        browser_refresh:       () => { call("state"); return null; },
        browser_visit:         (url) => { call("visit", { url: url }); return null; },

        browser_back:          () => (call("back").error ? 0 : 1),
        browser_forward:       () => (call("forward").error ? 0 : 1),
        browser_go_to_history: (i) => (call("go", { index: i }).error ? 0 : 1),

        browser_current_url:   () => state.current || "",
        browser_history_url:   (i) => state.history[i] || "",
        browser_history_count: () => state.count || 0,
        browser_current_index: () => (typeof state.index === "number" ? state.index : -1),

        browser_can_back:      () => (state.canBack ? 1 : 0),
        browser_can_forward:   () => (state.canForward ? 1 : 0),

        browser_back_url:      (i) => state.backStack[i] || "",
        browser_back_count:    () => state.backStack.length,
        browser_forward_url:   (i) => state.forwardStack[i] || "",
        browser_forward_count: () => state.forwardStack.length,

        browser_clear:         () => { call("clear"); return null; },

        browser_delete_history: (url) => (call("delete", { url: url }).error ? 0 : 1),
        browser_search_history: (url) => (call("search", { url: url }).found ? 1 : 0),

        browser_bookmark_add:    (url) => (call("bookmark_add", { url: url }).error ? 0 : 1),
        browser_bookmark_delete: (url) => (call("bookmark_delete", { url: url }).error ? 0 : 1),
        browser_bookmark_search: (url) => (call("bookmark_search", { url: url }).found ? 1 : 0),
        browser_bookmark_url:    (i) => state.bookmarks[i] || "",
        browser_bookmark_count:  () => state.bookmarks.length,

        browser_last_message:  () => message
    };

    return Promise.resolve({
        ccall: function (name, returnType, argTypes, args) {
            return handlers[name](...(args || []));
        }
    });
}
