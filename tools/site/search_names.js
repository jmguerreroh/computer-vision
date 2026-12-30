// A search for cv::GaussianBlur is a search for GaussianBlur: its cv would find
// every page. hooks.py puts this file before the search of Material, in both
// languages, so that it hears each query first (2 is the type of its message).
addEventListener('message', (event) => {
  const { type, data } = event.data;
  if (type !== 2) return;
  const query = data.replace(/\b\w+::(?=\w)/g, '');
  if (query === data) return;
  event.stopImmediatePropagation();
  dispatchEvent(new MessageEvent('message', { data: { type, data: query } }));
});
