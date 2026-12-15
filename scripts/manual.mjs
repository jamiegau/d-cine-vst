// SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
// Build the illustrated offline manual and optionally export the same articles to SvelteKit.
import { marked } from 'marked';
import { readFileSync, writeFileSync, mkdirSync, copyFileSync, existsSync } from 'node:fs';
import { resolve, join } from 'node:path';
import { fileURLToPath } from 'node:url';
const root = fileURLToPath(new URL('../', import.meta.url));
const docs = join(root, 'docs');
const out = join(root, 'build/manual');
const source = 'https://github.com/jamiegau/d-cine-vst';
const slugs = ['intro', 'loudness', 'upmix', 'hdr-light-budget', 'download'];
const site = process.argv[2] && resolve(process.argv[2]);
const route = 'cine-post-prod-tools';
const pages = [];
const images = new Set();
mkdirSync(out, { recursive: true });
for (const slug of slugs) {
  const md = readFileSync(join(docs, slug + '.md'), 'utf8');
  const [, title, summary] = md.match(/^# (.+)\n\n(.+)\n/);
  const sections = [];
  let html = marked.parse(md.replace(/^# .+\n\n.+\n/, ''))
    .replace(/<h2>(.*?)<\/h2>/g, (_, label) => {
      const id = 'section-' + (sections.length + 1);
      sections.push({ label, id });
      return '<h2 id="' + id + '">' + label + '</h2>';
    })
    .replace(/<table>/g, '<div class="scroll-table"><table>')
    .replace(/<\/table>/g, '</table></div>')
    .replace(/<p><img src="images\/([\w.-]+\.webp)" alt="([^"]*)"><\/p>/g, (_, file, alt) => {
      if (!existsSync(join(docs, 'images', file))) throw Error('Missing ' + file);
      images.add(file);
      return '<figure><a href="images/' + file + '" target="_blank" rel="noopener"><img loading="lazy" src="images/' +
        file + '" alt="' + alt + '"></a><figcaption>' + alt + '</figcaption></figure>';
    })
    .replace(/href="([a-z-]+)\.md"/g, (_, key) => {
      if (!slugs.includes(key)) throw Error('Invalid chapter ' + key);
      return 'href="' + key + '.html"';
    });
  if (/\.md"|<script|<iframe|javascript:/i.test(html)) throw Error('Unexpected link or markup in ' + slug);
  pages.push({ slug, title, summary, sections, html });
}
for (const page of pages) {
  const nav = pages.map(p => '<a href="' + p.slug + '.html">' + p.title + '</a>').join(' · ');
  const toc = page.sections.map(s => '<li><a href="#' + s.id + '">' + s.label + '</a></li>').join('');
  writeFileSync(join(out, page.slug + '.html'), `<!doctype html><html lang="en-AU">
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>${page.title} | D-Cine</title>
<style>body{font:17px/1.65 system-ui,sans-serif;color:#14243a;max-width:960px;margin:4% auto;padding:0 4%}h1,h2{line-height:1.25}h2{margin-top:2em}a{color:#07568d}details{margin:1em 0}summary{color:#07568d;cursor:pointer;font-weight:600}figure{margin:2em 0;text-align:center}img{max-width:100%;border-radius:6px}figcaption,nav{font-size:.9em}table{border-collapse:collapse;width:100%}td,th{padding:10px;border:1px solid #cad4de;text-align:left}th{background:#edf4fb}.scroll-table{overflow:auto}code{overflow-wrap:anywhere}pre{overflow:auto;padding:1em;background:#edf4fb}li{margin-bottom:.4em}footer{margin-top:3em;border-top:1px solid #cad4de;padding:1em 0}@media print{nav,details{display:none}figure,tr{break-inside:avoid}}</style>
<nav>${nav}</nav><h1>${page.title}</h1><p>${page.summary}</p>
<details><summary>In this chapter</summary><ul>${toc}</ul></details>${page.html}
<footer><a href="${source}">D-Cine · Open source under MIT</a></footer></html>\n`);
}
mkdirSync(join(out, 'images'), { recursive: true });
for (const file of images) copyFileSync(join(docs, 'images', file), join(out, 'images', file));
if (site) {
  if (!existsSync(join(site, 'src/routes/+layout.svelte'))) throw Error('Expected SvelteKit root');
  const dir = join(site, 'src/routes', route);
  const assets = join(site, 'static', route, 'images');
  mkdirSync(dir, { recursive: true });
  mkdirSync(assets, { recursive: true });
  for (const file of images) copyFileSync(join(docs, 'images', file), join(assets, file));
  for (const p of pages) {
    p.html = p.html.replaceAll('"images/', '"../images/').replace(/href="([a-z-]+)\.html"/g, 'href="../$1/"');
  }
  writeFileSync(join(dir, 'manual.json'), JSON.stringify({ source, pages }, null, 2) + '\n');
}
console.log('Built ' + pages.length + ' chapters, ' + images.size + ' images');
