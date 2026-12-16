(set-logic QF_BV)
(assert (not (and true (= (_ bv31 32) (_ bv31 32)))))
(check-sat)
