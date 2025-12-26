package datastructures

import (
	"encoding/binary"
	"errors"
	"io"
	"strings"
)

type Queue struct {
	data []string
}

func NewQueue() *Queue {
	return &Queue{
		data: make([]string, 0),
	}
}

func (q *Queue) Push(value string) {
	q.data = append(q.data, value)
}

func (q *Queue) Pop() (string, error) {
	if len(q.data) == 0 {
		return "", errors.New("queue is empty")
	}
	val := q.data[0]
	q.data = q.data[1:]
	return val, nil
}

func (q *Queue) Empty() bool {
	return len(q.data) == 0
}

func (q *Queue) Serialize() string {
	return strings.Join(q.data, " ")
}

func (q *Queue) Deserialize(str string) {
	q.data = make([]string, 0)
	if str == "" {
		return
	}
	parts := strings.Split(str, " ")
	for _, p := range parts {
		q.Push(p)
	}
}

func (q *Queue) SerializeBinary(w io.Writer) error {
	size := int64(len(q.data))
	if err := binary.Write(w, binary.LittleEndian, size); err != nil {
		return err
	}
	for _, str := range q.data {
		strLen := int64(len(str))
		if err := binary.Write(w, binary.LittleEndian, strLen); err != nil {
			return err
		}
		if _, err := w.Write([]byte(str)); err != nil {
			return err
		}
	}
	return nil
}

func (q *Queue) DeserializeBinary(r io.Reader) error {
	var size int64
	if err := binary.Read(r, binary.LittleEndian, &size); err != nil {
		return err
	}
	q.data = make([]string, 0, size)
	for i := int64(0); i < size; i++ {
		var strLen int64
		if err := binary.Read(r, binary.LittleEndian, &strLen); err != nil {
			return err
		}
		buf := make([]byte, strLen)
		if _, err := io.ReadFull(r, buf); err != nil {
			return err
		}
		q.data = append(q.data, string(buf))
	}
	return nil
}
