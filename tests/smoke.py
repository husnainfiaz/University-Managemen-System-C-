"""Integration test using the compiled C++ application and a temporary database."""
import subprocess, sqlite3, tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'test.db'
    export=Path(tmp)/'fees.csv'
    commands=['2','3','CS-001','Demo Student','','Computing','3','3','CS-001','Duplicate','','Computing','3','4','1','','Edited Student','','','','2','Edited','0',
              '3','3','F-001','Demo Faculty','','Computing','0',
              '4','3','CS101','Programming','3','1','0',
              '5','3','1','1','Fall 2026','88','0',
              '6','3','1','2026-12-01','Present','3','1','2026-12-02','Absent','3','1','2026-02-30','Present','0',
              '7','3','1','Fall 2026','25000','10000','3','1','Spring','100','101','0',
              '1','8','n','9','y',str(export),'2','5','1','DELETE','0','0']
    p=subprocess.run([str(root/'ums'),str(path),str(root/'schema.sql')],input='\n'.join(commands)+'\n',text=True,capture_output=True,check=True,timeout=15)
    assert 'Edited Student' in p.stdout, p.stdout
    assert p.stdout.count('Error:')==4,p.stdout
    with sqlite3.connect(path) as db:
        assert db.execute('select count(*) from students').fetchone()==(1,)
        assert db.execute('select grade,attendance_pct from student_results').fetchone()==('A',50.0)
        assert db.execute('select outstanding from fee_report').fetchone()==(15000,)
    assert '15000' in export.read_text()
print('C++ integration test passed: CRUD, search, constraints, reports and CSV export.')
