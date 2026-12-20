# /// script
# requires-python = ">=3.10"
# dependencies = ["playwright"]
# ///
from pathlib import Path
import os
os.chdir(Path(__file__).resolve().parent / "dist")
from playwright.sync_api import sync_playwright
from shutil import which
from tempfile import TemporaryDirectory
with sync_playwright() as pw,TemporaryDirectory() as temp:
 b=pw.chromium.launch(executable_path=which('chromium'))
 p=b.new_page(viewport=dict(width=1320,height=960))
 errors=[]
 p.on('pageerror',lambda e: errors.append(str(e)))
 p.set_default_timeout(120000)
 p.set_viewport_size(dict(width=1360,height=1160))
 p.on('pageerror',lambda e: print(e.stack[:500]))
 p.goto(Path('Gallerie.html').resolve().as_uri())
 print('Avvio',errors,p.evaluate('[m.t,!!m.guide]'));assert not errors
 p.select_option('#sizeWorld','4');p.click('#generateReserve')
 p.locator('#gallery47').screenshot(path='Gallerie.png',style='#toast40{display:none!important}')
 p.focus('#hall47');p.keyboard.press('ArrowRight');p.wait_for_function('galleryState47.which===1')
 p.keyboard.press('Enter');assert p.is_visible('#lens47');p.click('#swap47');p.click('#close47')
 p.click('#next47');assert p.evaluate('galleryState47.room===1')
 p.locator('#gallery47').screenshot(path='SalaErbario47.png',style='#toast40{display:none!important}')
 p.select_option('#pick47','5');p.click('#flip47');p.click('#go47')
 assert p.evaluate('branchId43===5')
 p.locator('#rooms47 button').nth(2).click();assert p.is_disabled('#inspect47')
 p.click('#month47');p.wait_for_function('m.t===30&&!running')
 print(p.inner_text('#gallery47')[-650:],errors)
 assert p.evaluate('galleryState47.items.length===14')
 p.locator('#gallery47').screenshot(path='SalaFossili47.png',style='#toast40{display:none!important}')
 p.click('#flip47');p.click('#go47');assert p.evaluate('index37>=0')
 p.locator('#rooms47 button').nth(3).click();p.check('#lost47')
 print(p.inner_text('#facts47'),errors)
 assert p.evaluate('galleryState47.items.length===61')
 p.locator('#gallery47').screenshot(path='Diorami47.png',style='#toast40{display:none!important}')
 p.click('#inspect47');assert p.is_visible('#lens47');p.click('#close47')
 for name in ['Prima47','Dopo47']:
  with p.expect_download() as e:p.click('#png47')
  e.value.save_as(name+'.png')
  p.click('#flip47')
 p.select_option('#from47','1');p.select_option('#to47','3')
 p.set_viewport_size(dict(width=390,height=844))
 assert p.evaluate('document.documentElement.scrollWidth<=innerWidth'),p.evaluate('document.documentElement.scrollWidth')
 with p.expect_download() as e:p.click('#save')
 path=Path(temp)/'galleria.json';e.value.save_as(path)
 p.click('#week47');p.wait_for_function('m.t===36&&!running')
 p.set_input_files('#open',path);p.wait_for_function('m.t===30&&m.guide',timeout=20000)
 print('Gallerie OK',errors);assert not errors
 b.close()
