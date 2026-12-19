"""Verify the actual linked strings with SlipStream's existing identifier."""
from pathlib import Path
import struct,sys,unittest.mock as mock
sys.path.insert(0,str(Path.home()/'dev/SlipStream/tools'))
import can_record
for variant,mode in [('rx','rx1'),('opt','opt1')]:
 p=Path('build',variant,'canable2-16e7497-'+mode+'.bin')
 b=p.read_bytes()
 sp,pc=struct.unpack_from('<II',b)
 assert sp==0x20008000 and pc&1 and 0x8000000<pc<0x8000000+len(b)<=0x8010000
 marker=('16e7497-'+mode+' ').encode()
 offset=b.index(marker+b'github.com/normaldotcom/canable2-fw.git\r')
 reply=b[offset:b.index(b'\r',offset)]
 with mock.patch.object(can_record.termios,'tcflush'),mock.patch.object(can_record,'command') as cmd,mock.patch.object(can_record,'lines',return_value=[reply]):
  can_record.identify(-1)
  cmd.assert_called_once_with(-1,'V')
 print(p,len(b))
