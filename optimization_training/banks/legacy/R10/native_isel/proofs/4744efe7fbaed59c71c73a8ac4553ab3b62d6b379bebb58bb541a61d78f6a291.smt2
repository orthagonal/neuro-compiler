(set-logic QF_BV)
(assert (not (and true (= (_ bv0 32) (_ bv0 32)))))
(check-sat)
