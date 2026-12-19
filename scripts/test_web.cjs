// Run with Node and Playwright. Intercept every request, including the initial document.
const {chromium}=require('playwright'), fs=require('node:fs'), assert=require('node:assert/strict')
const html=fs.readFileSync('data/web/index.html','utf8')
const config=JSON.parse(fs.readFileSync('data/config/default.json','utf8'))
const srs=fs.readFileSync('docs/SRS.md','utf8')
assert(!html.includes('apKey') && html.includes('開放熱點'))
const attack='<img src=x onerror=alert(1)>'
config.pages[0].lines[0].text=attack
config.deviceName=attack
;(async()=>{
 const browser=await chromium.launch({channel:'chrome',headless:true})
 try {
  for(const width of [360,1280]){
   const page=await browser.newPage({viewport:{width,height:800}})
   const errors=[]
   let rotation=0
   page.on('pageerror',e=>errors.push(e.message))
   page.on('dialog',d=>{errors.push(d.message());d.dismiss()})
   await page.route('**/*',async r=>{
    const u=new URL(r.request().url())
    if(u.origin!=='http://office.test'){errors.push(u.href);return r.abort()}
    if(u.pathname==='/')return r.fulfill({contentType:'text/html; charset=utf-8',body:html})
    if(u.pathname==='/api/login')return r.fulfill({json:{csrf:'test'}})
    if(r.request().headers()['x-csrf']!=='test')errors.push('csrf')
    if(u.pathname==='/api/status')return r.fulfill({json:{mode:'Help',version:'test',network:{activeMode:'AP',IP:'192.168.4.1'},display:{rotation,brightness:100,currentPageId:1},slideshow:config.slideshow}})
    if(u.pathname==='/api/display/next')return r.fulfill({json:{}})
    if(u.pathname==='/api/config')return r.fulfill({json:config})
    if(u.pathname==='/api/display/preview')return r.fulfill({body:Buffer.alloc(108800,255)})
    errors.push(u.pathname);return r.abort()
   })
   await page.goto('http://office.test/')
   await page.fill('#secret','test-only-fixture')
   await page.click('#login button')
   await page.waitForSelector('#pages article',{timeout:5000})
   assert.equal(await page.locator('#pages input:not([type=checkbox])').first().inputValue(),attack)
   assert.equal(await page.locator('img').count(),0)
   await page.getByText('預覽',{exact:true}).first().click()
   await page.waitForSelector('canvas:visible',{timeout:5000})
   await page.click('#tabs button:last-child')
   assert.match(await page.innerText('#mapping'),/B1 GPIO14 .*B2 GPIO0/)
   rotation=180
   await page.evaluate(()=>statusUpdate())
   assert.match(await page.innerText('#mapping'),/B1 GPIO0 .*B2 GPIO14/)
   const rows=await page.locator('table tr').evaluateAll(rs=>rs.slice(1).map(row=>Array.from(row.cells,c=>c.textContent)))
   assert.equal(rows.length,4)
   for(const row of rows)assert(srs.includes('| '+row.join(' | ')+' |'))
   for(const text of ['500 ms','2000 ms','30→60→90→30%','首尾停止','QR Code'])assert(html.includes(text))
   for(const tab of await page.locator('#tabs button').all()){
    await tab.click()
    assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))
   }
   await page.click('#tabs button:first-child')
   await page.locator('#pages input:not([type=checkbox])').first().fill('draft')
   await page.click('#next')
   await page.waitForSelector('#next:enabled')
   assert.equal(await page.locator('#pages input:not([type=checkbox])').first().inputValue(),'draft')
   const first=config.pages[0]
   config.pages=Array.from({length:50},(_,i)=>({...first,id:i+1}))
   await page.evaluate(()=>load())
   assert.equal(await page.locator('#pages article').count(),50)
   assert(await page.locator('#add').isHidden())
   config.pages.pop()
   await page.evaluate(()=>load())
   assert(await page.locator('#add').isVisible())
   config.pages=[first]
   assert.deepEqual(errors,[])
   await page.close()
   console.log('TC-051..054,061 UI fixture PASS',width)
  }
 } finally {await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
