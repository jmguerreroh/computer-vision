// The red bar along the bottom of the course slides, which grows as the talk
// goes on: here it grows as the page is read.
{
  const bar = document.createElement('div');
  bar.className = 'cv-progress';
  bar.innerHTML = '<span></span>';
  document.body.appendChild(bar);
  const fill = bar.firstChild;
  const update = () => {
    const max = document.documentElement.scrollHeight - window.innerHeight;
    fill.style.width = (max > 0 ? Math.min(100, (100 * window.scrollY) / max) : 0) + '%';
  };
  window.addEventListener('scroll', update, { passive: true });
  window.addEventListener('resize', update);
  update();
}
