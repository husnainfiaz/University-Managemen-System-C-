PRAGMA foreign_keys = ON;
CREATE TABLE IF NOT EXISTS students (
 id INTEGER PRIMARY KEY, roll_no TEXT NOT NULL UNIQUE CHECK(length(trim(roll_no))>0),
 name TEXT NOT NULL CHECK(length(trim(name))>0), email TEXT NOT NULL DEFAULT '',
 department TEXT NOT NULL CHECK(length(trim(department))>0), semester INTEGER NOT NULL CHECK(semester BETWEEN 1 AND 12)
);
CREATE TABLE IF NOT EXISTS faculty (
 id INTEGER PRIMARY KEY, staff_no TEXT NOT NULL UNIQUE CHECK(length(trim(staff_no))>0),
 name TEXT NOT NULL CHECK(length(trim(name))>0), email TEXT NOT NULL DEFAULT '',
 department TEXT NOT NULL CHECK(length(trim(department))>0)
);
CREATE TABLE IF NOT EXISTS courses (
 id INTEGER PRIMARY KEY, code TEXT NOT NULL UNIQUE CHECK(length(trim(code))>0),
 title TEXT NOT NULL CHECK(length(trim(title))>0), credits INTEGER NOT NULL CHECK(credits BETWEEN 1 AND 6),
 faculty_id INTEGER REFERENCES faculty(id) ON DELETE SET NULL
);
CREATE TABLE IF NOT EXISTS enrollments (
 id INTEGER PRIMARY KEY, student_id INTEGER NOT NULL REFERENCES students(id) ON DELETE RESTRICT,
 course_id INTEGER NOT NULL REFERENCES courses(id) ON DELETE RESTRICT,
 term TEXT NOT NULL CHECK(length(trim(term))>0), marks REAL CHECK(marks BETWEEN 0 AND 100),
 UNIQUE(student_id,course_id,term)
);
CREATE TABLE IF NOT EXISTS attendance (
 id INTEGER PRIMARY KEY, enrollment_id INTEGER NOT NULL REFERENCES enrollments(id) ON DELETE RESTRICT,
 day TEXT NOT NULL CHECK(length(day)=10 AND day GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]' AND date(day,'+0 days') IS NOT NULL AND date(day,'+0 days')=day),
 status TEXT NOT NULL CHECK(status IN ('Present','Absent','Late','Excused')), UNIQUE(enrollment_id,day)
);
CREATE TABLE IF NOT EXISTS fees (
 id INTEGER PRIMARY KEY, student_id INTEGER NOT NULL REFERENCES students(id) ON DELETE RESTRICT,
 term TEXT NOT NULL CHECK(length(trim(term))>0), amount INTEGER NOT NULL CHECK(amount>=0),
 paid INTEGER NOT NULL DEFAULT 0 CHECK(paid>=0 AND paid<=amount), UNIQUE(student_id,term)
);
CREATE INDEX IF NOT EXISTS idx_enrollment_course ON enrollments(course_id);
CREATE INDEX IF NOT EXISTS idx_attendance_enrollment ON attendance(enrollment_id);
CREATE INDEX IF NOT EXISTS idx_fees_student ON fees(student_id);
CREATE VIEW IF NOT EXISTS student_results AS
 SELECT s.roll_no,s.name,c.code,e.term,e.marks,
 CASE WHEN e.marks IS NULL THEN 'Pending' WHEN e.marks>=85 THEN 'A' WHEN e.marks>=75 THEN 'B' WHEN e.marks>=65 THEN 'C' WHEN e.marks>=50 THEN 'D' ELSE 'F' END AS grade,
 COUNT(a.id) AS sessions, ROUND(100.0*SUM(CASE WHEN a.status IN ('Present','Late') THEN 1 ELSE 0 END)/NULLIF(SUM(CASE WHEN a.status!='Excused' THEN 1 ELSE 0 END),0),1) AS attendance_pct
 FROM enrollments e JOIN students s ON s.id=e.student_id JOIN courses c ON c.id=e.course_id LEFT JOIN attendance a ON a.enrollment_id=e.id GROUP BY e.id;
CREATE VIEW IF NOT EXISTS fee_report AS SELECT s.roll_no,s.name,f.term,f.amount,f.paid,f.amount-f.paid AS outstanding FROM fees f JOIN students s ON s.id=f.student_id;
