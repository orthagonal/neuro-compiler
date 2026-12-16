(set-logic QF_BV)
(assert (not (and true (= (_ bv18 32) (_ bv18 32)))))
(check-sat)
