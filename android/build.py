# Maré Morta | Autoria: calielfpinheiro12-sketch
from pathlib import Path
import struct as st, hashlib,zlib,io,zipfile,datetime
from cryptography import x509
from cryptography.x509.oid import NameOID
from cryptography.hazmat.primitives import hashes
from cryptography.hazmat.primitives.asymmetric import rsa,padding
from cryptography.hazmat.primitives.serialization import Encoding,PublicFormat
U=lambda n:st.pack('<I',n)
H=lambda n:st.pack('<H',n)
L=lambda b:U(len(b))+b
def ul(n):
 a=b''
 while n>=128:a+=bytes([(n&127)|128]);n>>=7
 return a+bytes([n])
def align(b):b.extend(b'\0'*(-len(b)%4))
# A single Activity hosts the offline assets using the system WebView.
A='Landroid/app/Activity;';C='Lbr/fortaleza/maremorta/Teste16;';W='Landroid/webkit/WebView;';S='Landroid/webkit/WebSettings;';B='Landroid/os/Bundle;';V='V';Z='Z';T='Ljava/lang/String;';CTX='Landroid/content/Context;';VIEW='Landroid/view/View;';WIN='Landroid/view/Window;'
methods=[(C,'<init>',V,()),(A,'<init>',V,()),(C,'onCreate',V,(B,)),(A,'onCreate',V,(B,)),(W,'<init>',V,(CTX,)),(W,'getSettings',S,()),(S,'setJavaScriptEnabled',V,(Z,)),(W,'loadUrl',V,(T,)),(A,'setContentView',V,(VIEW,)),(A,'requestWindowFeature',Z,('I',)),(A,'getWindow',WIN,()),(WIN,'setFlags',V,('I','I'))]
url='file:///android_asset/index.html'
types=sorted({t for c,n,r,ps in methods for t in (c,r,*ps)})
short=lambda r,ps:''.join('L' if len(t)>1 else t for t in [r,*ps])
strings=sorted(set(types+[n for c,n,r,ps in methods]+[short(r,ps) for c,n,r,ps in methods]+[url]))
ti=types.index;si=strings.index
protos=sorted(set((r,ps) for c,n,r,ps in methods),key=lambda v:(ti(v[0]),tuple(map(ti,v[1]))))
methods0=list(methods);methods.sort(key=lambda m:(ti(m[0]),si(m[1]),protos.index(m[2:])))
idx=lambda n:methods.index(methods0[n])
def invoke(op,n,*regs):
 a=list(regs)+[0]*5
 return [op|(len(regs)<<12)|(a[4]<<8),idx(n),a[0]|(a[1]<<4)|(a[2]<<8)|(a[3]<<12)]
so=112;to=so+4*len(strings);po=to+4*len(types);mo=po+12*len(protos);co=mo+8*len(methods);data=co+32
buf=bytearray(data);chunks=[(0,1,0),(1,len(strings),so),(2,len(types),to),(3,len(protos),po),(5,len(methods),mo),(6,1,co)]
chunks.append((0x2002,len(strings),len(buf)))
for i,s in enumerate(strings):buf[so+i*4:so+i*4+4]=U(len(buf));buf+=ul(len(s))+s.encode()+b'\0'
for i,t in enumerate(types):buf[to+i*4:to+i*4+4]=U(si(t))
align(buf);param={};lists=sorted({ps for _,ps in protos if ps});chunks.append((0x1001,len(lists),len(buf)))
for ps in lists:param[ps]=len(buf);buf+=U(len(ps))+b''.join(H(ti(t)) for t in ps);align(buf)
for i,(r,ps) in enumerate(protos):buf[po+12*i:po+12*(i+1)]=st.pack('<III',si(short(r,ps)),ti(r),param.get(ps,0))
for i,(c,n,r,ps) in enumerate(methods):buf[mo+8*i:mo+8*i+8]=st.pack('<HHI',ti(c),protos.index((r,ps)),si(n))
chunks.append((0x2001,2,len(buf)))
def code(reg,ins,outs,words):
 align(buf);off=len(buf);buf.extend(st.pack('<4H2I',reg,ins,outs,0,0,len(words))+b''.join(map(H,words)));return off
ctor=code(1,1,1,invoke(0x70,1,0)+[14])
op=invoke(0x6f,3,3,4)+[0x1212]+invoke(0x6e,9,3,2)+invoke(0x6e,10,3)+[0x010c,0x0213,1024]+invoke(0x6e,11,1,2,2)
op +=[0x0022,ti(W)]+invoke(0x70,4,0,3)+invoke(0x6e,5,0)+[0x010c,0x1212]+invoke(0x6e,6,1,2)+invoke(0x6e,8,3,0)+[0x011a,si(url)]+invoke(0x6e,7,0,1)+[14]
create=code(5,2,3,op)
cd=len(buf);chunks.append((0x2000,1,cd));buf+=b'\0\0\1\1'+ul(idx(0))+ul(0x10001)+ul(ctor)+ul(idx(2))+ul(4)+ul(create)
buf[co:co+32]=st.pack('<8I',ti(C),1,ti(A),0,0xffffffff,0,cd,0)
align(buf);mp=len(buf);chunks.append((0x1000,1,mp));buf+=U(len(chunks))+b''.join(st.pack('<HHII',t,0,n,o) for t,n,o in chunks)
buf[:8]=b'dex\n035\0';buf[32:112]=st.pack('<20I',len(buf),112,0x12345678,0,0,mp,len(strings),so,len(types),to,len(protos),po,0,0,len(methods),mo,1,co,len(buf)-data,data)
buf[12:32]=hashlib.sha1(buf[32:]).digest();buf[8:12]=U(zlib.adler32(buf[12:])&0xffffffff)
# Binary Android manifest. Attributes carry their framework resource IDs.
ns='http://schemas.android.com/apk/res/android';nil=0xffffffff
ids={'icon':0x01010002,'label':0x01010001,'name':0x01010003,'exported':0x01010010,'screenOrientation':0x0101001e,'minSdkVersion':0x0101020c,'versionCode':0x0101021b,'versionName':0x0101021c,'targetSdkVersion':0x01010270,'allowBackup':0x01010280}
attrs=sorted(ids,key=ids.get);pool=attrs[:]
def ix(s):
 if s not in pool:pool.append(s)
 return pool.index(s)
def chunk(t,hs,body):return H(t)+H(hs)+U(8+len(body))+body
def node(t,body):return chunk(t,16,U(1)+U(nil)+body)
uri=ix(ns);prefix=ix('android');els=[]
els.append(node(0x100,U(prefix)+U(uri)))
def tag(name,props={},children=lambda:None):
 at=b''
 for key,val in sorted(props.items(),key=lambda p:ids.get(p[0],0)):
  typ=1 if key=="icon" else 0x12 if isinstance(val,bool) else 0x10 if isinstance(val,int) else 3
  value=(0xffffffff if val else 0) if typ==0x12 else val if typ in (1,0x10) else ix(val)
  at+=U(uri if key in ids else nil)+U(ix(key))+U(value if typ==3 else nil)+H(8)+bytes([0,typ])+U(value)
 ext=U(nil)+U(ix(name))+st.pack('<6H',20,20,len(props),0,0,0)
 els.append(node(0x102,ext+at));children();els.append(node(0x103,U(nil)+U(ix(name))))
def manifest():
 tag('uses-sdk',{'minSdkVersion':26,'targetSdkVersion':28})
 def activity():
  tag('intent-filter',{},lambda:(tag('action',{'name':'android.intent.action.MAIN'}),tag('category',{'name':'android.intent.category.LAUNCHER'})))
 tag('application',{'icon':0x7f010000,'label':'Maré Morta 1.6','allowBackup':False},lambda:tag('activity',{'name':C[1:-1].replace('/','.'),'label':'Maré Morta 1.6','exported':True,'screenOrientation':0},activity))
tag('manifest',{'package':'br.fortaleza.maremorta.teste','versionCode':17,'versionName':'1.6'},manifest)
els.append(node(0x101,U(prefix)+U(uri)))
raw=bytearray();offsets=b''
for s in pool:
 offsets+=U(len(raw));raw+=H(len(s.encode('utf-16le'))//2)+s.encode('utf-16le')+H(0)
align(raw)
sp=chunk(1,28,st.pack('<5I',len(pool),0,0,28+len(offsets),0)+offsets+raw)
axml=chunk(3,8,sp+chunk(0x180,8,b''.join(U(ids[k]) for k in attrs))+b''.join(els))
# APK Signature Scheme v2, RSA PKCS1 SHA-256, single testing identity.
# One unqualified Android drawable entry, package ID 0x7f.
def pool16(words):
 data=bytearray(); offsets=b''
 for w in words:
  offsets+=U(len(data));data+=H(len(w))+w.encode('utf-16le')+H(0)
 align(data)
 return chunk(1,28,st.pack('<5I',len(words),0,0,28+len(offsets),0)+offsets+data)
iconpath='res/drawable/mare_morta.png'
global_pool=pool16([iconpath]);types_pool=pool16(['drawable']);keys_pool=pool16(['mare_morta'])
spec=chunk(0x202,16,bytes([1,0,0,0])+U(1)+U(0))
config=U(64)+bytes(60)
entry=H(8)+H(0)+U(0)+H(8)+bytes([0,3])+U(0)
type_chunk=chunk(0x201,84,bytes([1,0,0,0])+U(1)+U(88)+config+U(0)+entry)
pkg_name='br.fortaleza.maremorta.teste'.encode('utf-16le').ljust(256,b'\0')
pkg=chunk(0x200,288,U(127)+pkg_name+st.pack('<5I',288,1,288+len(types_pool),1,0)+types_pool+keys_pool+spec+type_chunk)
resources=chunk(2,12,U(1)+global_pool+pkg)

f=io.BytesIO()
with zipfile.ZipFile(f,'w',zipfile.ZIP_DEFLATED) as z:
 z.write('upload/1000620452.png',iconpath);zi=zipfile.ZipInfo('resources.arsc');pad=(-f.tell()-30-len(zi.filename)-4)%4;zi.extra=st.pack('<HH',0xd935,pad)+bytes(pad);z.writestr(zi,resources)
 z.writestr('AndroidManifest.xml',axml);z.writestr('classes.dex',buf)
 for p in Path('mobile/assets').iterdir():
  if p.name.endswith('.ogg'):
   zi=zipfile.ZipInfo('assets/'+p.name);pad=(-f.tell()-30-len(zi.filename)-4)%4;zi.extra=st.pack('<HH',0xd935,pad)+bytes(pad);z.writestr(zi,p.read_bytes())
  else:z.write(p,'assets/'+p.name)
raw=f.getvalue();eoc=raw.rfind(b'PK\5\6');cd=st.unpack_from('<I',raw,eoc+16)[0];pieces=[raw[:cd],raw[cd:eoc],raw[eoc:]]
def digest(parts):
 chunks=[p[i:i+1048576] for p in parts for i in range(0,len(p),1048576)]
 return hashlib.sha256(b'\x5a'+U(len(chunks))+b''.join(hashlib.sha256(b'\xa5'+L(c)).digest() for c in chunks)).digest()
key=rsa.generate_private_key(public_exponent=65537,key_size=2048);name=x509.Name([x509.NameAttribute(NameOID.COMMON_NAME,'Maré Morta - calielfpinheiro12-sketch')]);now=datetime.datetime.now(datetime.timezone.utc)
cert=x509.CertificateBuilder().subject_name(name).issuer_name(name).public_key(key.public_key()).serial_number(x509.random_serial_number()).not_valid_before(now-datetime.timedelta(days=2)).not_valid_after(now+datetime.timedelta(days=3650)).sign(key,hashes.SHA256()).public_bytes(Encoding.DER)
alg=U(0x103);signed=L(L(alg+L(digest(pieces))))+L(L(cert))+L(b'')
sig=key.sign(signed,padding.PKCS1v15(),hashes.SHA256());key.public_key().verify(sig,signed,padding.PKCS1v15(),hashes.SHA256())
signer=L(signed)+L(L(alg+L(sig)))+L(key.public_key().public_bytes(Encoding.DER,PublicFormat.SubjectPublicKeyInfo))
pair=U(0x7109871a)+L(L(signer));q=lambda n:st.pack('<Q',n);size=len(pair)+32;block=q(size)+q(len(pair))+pair+q(size)+b'APK Sig Block 42'
end=bytearray(pieces[2]);end[16:20]=U(cd+len(block))
out=Path('Mare-Morta-1.6-Android-calielfpinheiro12-sketch.apk');out.write_bytes(pieces[0]+block+pieces[1]+end)
assert zipfile.ZipFile(out).testzip() is None
