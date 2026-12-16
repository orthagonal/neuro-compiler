(set-logic QF_BV)
(assert (not (and true (= (_ bv16 32) (_ bv16 32)))))
(check-sat)
