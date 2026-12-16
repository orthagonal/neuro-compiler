(set-logic QF_BV)
(assert (not (and true (= (_ bv11 32) (_ bv11 32)))))
(check-sat)
