(set-logic QF_BV)
(assert (not (and true (= (_ bv17 32) (_ bv17 32)))))
(check-sat)
