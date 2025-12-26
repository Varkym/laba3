package datastructures

import (
	"encoding/binary"
	"errors"
	"io"
	"strings"
)

type Array struct {
	data []string
}

func NewArray() *Array {
	return &Array{
		data: make([]string, 0),
	}
}

func (a *Array) PushBack(value string) {
	a.data = append(a.data, value)
}

func (a *Array) Insert(index int, value string) error {
	if index < 0 || index > len(a.data) {
		return errors.New("index out of bounds")
	}
	if index == len(a.data) {
		a.PushBack(value)
		return nil
	}
	a.data = append(a.data[:index+1], a.data[index:]...)
	a.data[index] = value
	return nil
}

func (a *Array) Get(index int) (string, error) {
	if index < 0 || index >= len(a.data) {
		return "", errors.New("index out of bounds")
	}
	return a.data[index], nil
}

func (a *Array) Remove(index int) error {
	if index < 0 || index >= len(a.data) {
		return errors.New("index out of bounds")
	}
	a.data = append(a.data[:index], a.data[index+1:]...)
	return nil
}

func (a *Array) Set(index int, value string) error {
	if index < 0 || index >= len(a.data) {
		return errors.New("index out of bounds")
	}
	a.data[index] = value
	return nil
}

func (a *Array) Size() int {
	return len(a.data)
}

func (a *Array) Clear() {
	a.data = make([]string, 0)
}

func (a *Array) Serialize() string {
	return strings.Join(a.data, " ")
}

func (a *Array) Deserialize(str string) {
	if str == "" {
		a.data = make([]string, 0)
		return
	}
	a.data = strings.Split(str, " ")
}

func (a *Array) SerializeBinary(w io.Writer) error {
	size := int64(len(a.data))
	if err := binary.Write(w, binary.LittleEndian, size); err != nil {
		return err
	}
	for _, str := range a.data {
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

func (a *Array) DeserializeBinary(r io.Reader) error {
	var size int64
	if err := binary.Read(r, binary.LittleEndian, &size); err != nil {
		return err
	}
	a.data = make([]string, 0, size)
	for i := int64(0); i < size; i++ {
		var strLen int64
		if err := binary.Read(r, binary.LittleEndian, &strLen); err != nil {
			return err
		}
		buf := make([]byte, strLen)
		if _, err := io.ReadFull(r, buf); err != nil {
			return err
		}
		a.data = append(a.data, string(buf))
	}
	return nil
}
