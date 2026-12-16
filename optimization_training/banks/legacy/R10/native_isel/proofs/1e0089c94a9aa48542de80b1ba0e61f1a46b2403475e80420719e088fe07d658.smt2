(set-logic QF_BV)
(assert (not (and true (= (bvsub (_ bv64 32) (_ bv11 32)) (_ bv53 32)))))
(check-sat)
