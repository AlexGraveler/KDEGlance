#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Synthetic two-sheet / three-slide fixtures; converters remain optional."""
import os,sys,pathlib,subprocess,tempfile,json,time
out=pathlib.Path(sys.argv[2]).resolve();out.mkdir(parents=True,exist_ok=True)
office='/usr/bin/libreoffice'
if not os.access(office,os.X_OK) or not pathlib.Path('/usr/lib/libreoffice/program/libscfiltlo.so').exists() or not pathlib.Path('/usr/lib/libreoffice/program/libsdlo.so').exists():
 print('SKIP: optional LibreOffice Calc and Impress are required for expanded fixtures');sys.exit(77)
ns='xmlns:office="urn:oasis:names:tc:opendocument:xmlns:office:1.0" xmlns:table="urn:oasis:names:tc:opendocument:xmlns:table:1.0" xmlns:text="urn:oasis:names:tc:opendocument:xmlns:text:1.0" xmlns:draw="urn:oasis:names:tc:opendocument:xmlns:drawing:1.0" xmlns:style="urn:oasis:names:tc:opendocument:xmlns:style:1.0" xmlns:svg="urn:oasis:names:tc:opendocument:xmlns:svg-compatible:1.0" xmlns:fo="urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0"'
sheets=''
for sheet in range(2):
 rows=''
 for row in range(24):
  rows+='<table:table-row>'+''.join('<table:table-cell office:value-type="string"><text:p>Sheet%dR%dC%d</text:p></table:table-cell>'%(sheet+1,row+1,col+1) for col in range(32))+'</table:table-row>'
 sheets+='<table:table table:name="Sheet%d">'%sheet+'<table:table-column table:style-name="widecol" table:number-columns-repeated="32"/>'+rows+'</table:table>'
(out/'wide.fods').write_text('<?xml version="1.0"?><office:document '+ns+' office:version="1.2" office:mimetype="application/vnd.oasis.opendocument.spreadsheet"><office:automatic-styles><style:style style:name="widecol" style:family="table-column"><style:table-column-properties style:column-width="3.5cm"/></style:style></office:automatic-styles><office:body><office:spreadsheet>'+sheets+'</office:spreadsheet></office:body></office:document>')
styles='<office:automatic-styles><style:page-layout style:name="pm"><style:page-layout-properties fo:page-width="28cm" fo:page-height="15.75cm" style:print-orientation="landscape"/></style:page-layout></office:automatic-styles><office:master-styles><style:master-page style:name="Default" style:page-layout-name="pm"/></office:master-styles>'
slides=''.join('<draw:page draw:name="Slide%d" draw:master-page-name="Default"><draw:frame svg:x="2cm" svg:y="2cm" svg:width="24cm" svg:height="6cm"><draw:text-box><text:p>Slide%d selectable presentation text</text:p></draw:text-box></draw:frame></draw:page>'%(i,i) for i in range(1,4))
(out/'slides.fodp').write_text('<?xml version="1.0"?><office:document '+ns+' office:version="1.2" office:mimetype="application/vnd.oasis.opendocument.presentation">'+styles+'<office:body><office:presentation>'+slides+'</office:presentation></office:body></office:document>')
formats=[('wide.fods','xls','MS Excel 97'),('wide.fods','xlsx','Calc MS Excel 2007 XML'),('wide.fods','xlsm','Calc MS Excel 2007 VBA XML'),('wide.fods','ods','calc8'),('wide.fods','ots','calc8_template'),('slides.fodp','ppt','MS PowerPoint 97'),('slides.fodp','pptx','Impress MS PowerPoint 2007 XML'),('slides.fodp','pptm','Impress MS PowerPoint 2007 XML VBA'),('slides.fodp','pps','MS PowerPoint 97 AutoPlay'),('slides.fodp','ppsx','Impress MS PowerPoint 2007 XML AutoPlay'),('slides.fodp','odp','impress8'),('slides.fodp','otp','impress8_template')]
env={**os.environ,'SAL_USE_VCLPLUGIN':'svp'}
with tempfile.TemporaryDirectory(prefix='kdeglance-expanded-') as profile:
 for source,ext,filter_name in formats:
  p=subprocess.run([office,'-env:UserInstallation='+pathlib.Path(profile).as_uri(),'--headless','--nologo','--norestore','--convert-to',ext+':'+filter_name,'--outdir',str(out),str(out/source)],env=env,capture_output=True,text=True,timeout=60)
  target=out/(pathlib.Path(source).stem+'.'+ext)
  if p.returncode or not target.is_file() or not target.stat().st_size:raise RuntimeError('fixture '+str(target)+' failed: '+p.stdout+p.stderr)
if sys.argv[1]!='--generate-only':
 subprocess.run([sys.argv[1],'--probe-formats',str(out)],env={**env,'QT_QPA_PLATFORM':'offscreen'},check=True,timeout=300)
if len(sys.argv)>3:
 subprocess.run([sys.argv[3],str(out)],env={**env,'QT_QPA_PLATFORM':'offscreen'},check=True,timeout=300)
print('PASS: generated '+str(len(formats)+2)+' real spreadsheet/presentation formats',flush=True)
